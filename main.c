
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(
    int, notify_request_t*, size_t, int
);

static void notify(const char *msg)
{
    notify_request_t req;

    memset(&req, 0, sizeof(req));

    snprintf(req.message, sizeof(req.message),
             "%s", msg ? msg : "Unknown error");

    sceKernelSendNotificationRequest(
        0, &req, sizeof(req), 0
    );
}

#define DDD_GET_STATUS 0xC0284406

struct ddd_ioctl {
    uint8_t pad[4];
    int32_t in_size;
    uint8_t *in_buf;
    int32_t out_size;
    uint8_t *out_buf;
    uint32_t status;
    uint32_t pad2;
};

static uint32_t ddd_call(
    int fd,
    unsigned long code,
    uint8_t *in,
    int in_size,
    uint8_t *out,
    int out_size
)
{
    struct ddd_ioctl arg;

    memset(&arg, 0, sizeof(arg));

    arg.in_size = in_size;
    arg.in_buf = in;
    arg.out_size = out_size;
    arg.out_buf = out;

    int ret = ioctl(fd, code, &arg);

    if (ret != 0) {
        printf("ioctl failed: %s (errno=%d)\n",
               strerror(errno), errno);

        return UINT32_MAX;
    }

    return arg.status;
}

int main(void)
{
    char msg[256];

    printf("DDD Diagnostic\n");

    int ddd_fd = open("/dev/ddd", O_RDONLY);

    if (ddd_fd < 0) {
        snprintf(msg, sizeof(msg),
                 "/dev/ddd: %s", strerror(errno));

        printf("%s\n", msg);
        notify(msg);

        return 1;
    }

    uint8_t status_buf[16];

    memset(status_buf, 0, sizeof(status_buf));

    uint32_t st = ddd_call(
        ddd_fd,
        DDD_GET_STATUS,
        NULL,
        0,
        status_buf,
        4
    );

    printf("Query status: 0x%08x\n", st);

    uint32_t ps = 0;

    memcpy(&ps, status_buf, sizeof(ps));

    const char *names[] = {
        "PAIRED",
        "PAIRED_TO_ANOTHER",
        "NOT_PAIRED",
        "REGISTER_INCOMPLETE",
        "DELETE_INCOMPLETE",
        "FACTORY_PAIRED",
        "FACTORY_PAIRED_TO_ANOTHER"
    };

    if (st != 0) {
        snprintf(msg, sizeof(msg),
                 "DDD query failed: 0x%08x", st);
    }
    else if (ps < sizeof(names) / sizeof(names[0])) {
        snprintf(msg, sizeof(msg),
                 "DDD Status: %u (%s)",
                 ps, names[ps]);
    }
    else {
        snprintf(msg, sizeof(msg),
                 "DDD Status: %u (UNKNOWN)", ps);
    }

    printf("%s\n", msg);
    notify(msg);

    close(ddd_fd);

    return st == 0 ? 0 : 1;
}
