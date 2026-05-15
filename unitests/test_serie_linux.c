#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

#include <fcntl.h>
#include <termios.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "../serie-linux.h"


extern int df;


int __wrap_open(const char *path, int flags, ...) {
    check_expected_ptr(path);
    return (int)mock();
}

ssize_t __wrap_read(int fd, void *buf, size_t count) {
    (void)fd;
    const char *fake_data = (const char *)mock();
    if (fake_data) {
        size_t len = strlen(fake_data);
        if (len >= count) len = count - 1;
        memcpy(buf, fake_data, len);
        ((char *)buf)[len] = '\0';
        return (ssize_t)len;
    }
    return 0;
}

ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    (void)fd; (void)buf;
    return (ssize_t)mock();
}

int __wrap_close(int fd) {
    (void)fd;
    return 0;
}

int __wrap_tcgetattr(int fd, struct termios *t) {
    (void)fd; (void)t;
    return 0;
}

int __wrap_tcsetattr(int fd, int action, const struct termios *t) {
    (void)fd; (void)action; (void)t;
    return 0;
}

int __wrap_cfsetispeed(struct termios *t, speed_t speed) {
    (void)t; (void)speed;
    return 0;
}

int __wrap_cfsetospeed(struct termios *t, speed_t speed) {
    (void)t; (void)speed;
    return 0;
}


static int setup(void **state) {
    df = -1;
    (void)state;
    return 0;
}


static void test_init_succes(void **state) {
    (void)state;
    expect_string(__wrap_open, path, "/dev/ttyUSB0");
    will_return(__wrap_open, 3);

    int res = init_liaison_serie();
    assert_int_equal(res, 0);
    assert_int_equal(df, 3);
}

static void test_init_echec_port_absent(void **state) {
    (void)state;
    expect_string(__wrap_open, path, "/dev/ttyUSB0");
    will_return(__wrap_open, -1);

    int res = init_liaison_serie();
    assert_int_equal(res, 1);   /* retourne 1 en cas d'erreur */
}


static void test_lecture_valeur_entiere(void **state) {
    (void)state;
    df = 3; /* simuler un port ouvert */
    will_return(__wrap_read,  "1234");
    will_return(__wrap_write, 1);

    int res = lecture_liaison_serie();
    assert_int_equal(res, 1234);
}

static void test_lecture_zero(void **state) {
    (void)state;
    df = 3;
    will_return(__wrap_read,  "0");
    will_return(__wrap_write, 1);

    int res = lecture_liaison_serie();
    assert_int_equal(res, 0);
}

static void test_lecture_buffer_vide(void **state) {
    (void)state;
    df = 3;
    will_return(__wrap_read,  NULL);  /* 0 octets lus */
    will_return(__wrap_write, 1);

    int res = lecture_liaison_serie();
    assert_int_equal(res, 0);
}

static void test_lecture_sans_init(void **state) {
    (void)state;
    df = -1;
    int res = lecture_liaison_serie();
    assert_int_equal(res, 1);
}

static void test_lecture_valeur_negative(void **state) {
    (void)state;
    df = 3;
    will_return(__wrap_read,  "-500");
    will_return(__wrap_write, 1);

    int res = lecture_liaison_serie();
    assert_int_equal(res, -500);
}


static void test_close_remet_df_a_moins_un(void **state) {
    (void)state;
    df = 3;
    close_serie();
    assert_int_equal(df, -1);
}



int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup(test_init_succes,             setup),
        cmocka_unit_test_setup(test_init_echec_port_absent,  setup),
        
        cmocka_unit_test_setup(test_lecture_valeur_entiere,  setup),
        cmocka_unit_test_setup(test_lecture_zero,            setup),
        cmocka_unit_test_setup(test_lecture_buffer_vide,     setup),
        cmocka_unit_test_setup(test_lecture_sans_init,       setup),
        cmocka_unit_test_setup(test_lecture_valeur_negative, setup),
        
        cmocka_unit_test_setup(test_close_remet_df_a_moins_un, setup),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}