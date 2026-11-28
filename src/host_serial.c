#include "frmewrk/host_serial.h"

#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#endif

static bool set_handle_defaults(host_serial_t *serial)
{
    if (serial == NULL) {
        return false;
    }
    serial->handle = (intptr_t)-1;
    serial->baud_rate = 0u;
    serial->initialized = false;
    return true;
}

#if defined(_WIN32)

bool host_serial_open(host_serial_t *serial, const char *device,
                      uint32_t baud_rate)
{
    if (serial == NULL || device == NULL || baud_rate == 0u) {
        return false;
    }
    set_handle_defaults(serial);
    HANDLE handle = CreateFileA(device, GENERIC_READ | GENERIC_WRITE, 0,
                                NULL, OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    DCB dcb;
    ZeroMemory(&dcb, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(handle, &dcb)) {
        CloseHandle(handle);
        return false;
    }
    dcb.BaudRate = baud_rate;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    if (!SetCommState(handle, &dcb)) {
        CloseHandle(handle);
        return false;
    }
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 1u;
    timeouts.ReadTotalTimeoutConstant = 20u;
    timeouts.ReadTotalTimeoutMultiplier = 1u;
    if (!SetCommTimeouts(handle, &timeouts)) {
        CloseHandle(handle);
        return false;
    }
    serial->handle = (intptr_t)handle;
    serial->baud_rate = baud_rate;
    strncpy(serial->path, device, sizeof(serial->path) - 1u);
    serial->path[sizeof(serial->path) - 1u] = '\0';
    serial->initialized = true;
    return true;
}

bool host_serial_close(host_serial_t *serial)
{
    if (serial == NULL || !serial->initialized) {
        return false;
    }
    const bool closed =
        CloseHandle((HANDLE)(intptr_t)serial->handle) != 0;
    set_handle_defaults(serial);
    serial->path[0] = '\0';
    return closed;
}

bool host_serial_write(host_serial_t *serial, const uint8_t *data,
                       size_t length)
{
    if (serial == NULL || !serial->initialized ||
        data == NULL || length == 0u) {
        return false;
    }
    DWORD written = 0u;
    return WriteFile((HANDLE)(intptr_t)serial->handle, data,
                     (DWORD)length, &written, NULL) &&
        written == length;
}

bool host_serial_read(host_serial_t *serial, uint8_t *data,
                      size_t capacity, size_t *length,
                      uint32_t timeout_ms)
{
    if (serial == NULL || !serial->initialized ||
        data == NULL || capacity == 0u || length == NULL) {
        return false;
    }
    DWORD read = 0u;
    COMMTIMEOUTS timeouts;
    if (!GetCommTimeouts((HANDLE)(intptr_t)serial->handle, &timeouts)) {
        return false;
    }
    timeouts.ReadTotalTimeoutConstant = timeout_ms;
    timeouts.ReadTotalTimeoutMultiplier = 0u;
    if (!SetCommTimeouts((HANDLE)(intptr_t)serial->handle, &timeouts)) {
        return false;
    }
    const bool ok =
        ReadFile((HANDLE)(intptr_t)serial->handle, data,
                 (DWORD)capacity, &read, NULL) != 0;
    *length = ok ? read : 0u;
    return ok;
}

#else

bool host_serial_open(host_serial_t *serial, const char *device,
                      uint32_t baud_rate)
{
    if (serial == NULL || device == NULL || baud_rate == 0u) {
        return false;
    }
    set_handle_defaults(serial);
    const int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        return false;
    }

    struct termios tty;
    memset(&tty, 0, sizeof(tty));
    if (tcgetattr(fd, &tty) != 0) {
        close(fd);
        return false;
    }
    speed_t speed;
    switch (baud_rate) {
    case 9600u: speed = B9600; break;
    case 19200u: speed = B19200; break;
    case 38400u: speed = B38400; break;
    case 57600u: speed = B57600; break;
#ifdef B115200
    case 115200u: speed = B115200; break;
#endif
#ifdef B230400
    case 230400u: speed = B230400; break;
#endif
    default:
        close(fd);
        return false;
    }
    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | CSTOPB | CSIZE);
    tty.c_cflag |= CS8;
#ifdef CRTSCTS
    tty.c_cflag &= ~CRTSCTS;
#endif
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ECHONL | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL);
    tty.c_oflag &= ~OPOST;
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 1;
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        close(fd);
        return false;
    }
    serial->handle = (intptr_t)fd;
    serial->baud_rate = baud_rate;
    strncpy(serial->path, device, sizeof(serial->path) - 1u);
    serial->path[sizeof(serial->path) - 1u] = '\0';
    serial->initialized = true;
    return true;
}

bool host_serial_close(host_serial_t *serial)
{
    if (serial == NULL || !serial->initialized) {
        return false;
    }
    const bool closed =
        close((int)serial->handle) == 0;
    set_handle_defaults(serial);
    serial->path[0] = '\0';
    return closed;
}

bool host_serial_write(host_serial_t *serial, const uint8_t *data,
                       size_t length)
{
    if (serial == NULL || !serial->initialized ||
        data == NULL || length == 0u) {
        return false;
    }
    size_t written = 0u;
    while (written < length) {
        ssize_t result =
            write((int)serial->handle, &data[written], length - written);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (result == 0) {
            return false;
        }
        written += (size_t)result;
    }
    return true;
}

bool host_serial_read(host_serial_t *serial, uint8_t *data,
                      size_t capacity, size_t *length,
                      uint32_t timeout_ms)
{
    if (serial == NULL || !serial->initialized ||
        data == NULL || capacity == 0u || length == NULL) {
        return false;
    }
    (void)timeout_ms;
    ssize_t result =
        read((int)serial->handle, data, capacity);
    if (result < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            *length = 0u;
            return true;
        }
        return false;
    }
    *length = (size_t)result;
    return true;
}

#endif

bool host_serial_write_frame(host_serial_t *serial, const frame_t *frame)
{
    if (serial == NULL || frame == NULL) {
        return false;
    }
    uint8_t encoded[FRAME_MAX_WIRE_SIZE];
    const size_t length = frame_encode(frame, encoded, sizeof(encoded));
    return length != 0u && host_serial_write(serial, encoded, length);
}

bool host_serial_read_frame(host_serial_t *serial, frame_t *frame,
                            uint32_t timeout_ms)
{
    if (serial == NULL || frame == NULL) {
        return false;
    }
    frame_parser_t parser;
    frame_parser_init(&parser);
    uint32_t elapsed = 0u;
    while (elapsed <= timeout_ms) {
        uint8_t bytes[64];
        size_t length = 0u;
        if (!host_serial_read(serial, bytes, sizeof(bytes),
                              &length, 10u)) {
            return false;
        }
        for (size_t i = 0u; i < length; ++i) {
            const int result = frame_parser_feed(&parser, bytes[i], frame);
            if (result == 1) {
                return true;
            }
            if (result < 0) {
                return false;
            }
        }
        elapsed += 10u;
#if defined(_WIN32)
        Sleep(10u);
#else
        usleep(10000u);
#endif
    }
    return false;
}
