/* Comparison checks for the C replacements of former assembly helpers. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static int failures;

static void expect_eq_i64(const char *name, long long got, long long want)
{
    if (got != want) {
        printf("FAIL %s: got %lld want %lld\n", name, got, want);
        failures++;
    }
}

static int32_t mad_mul(int32_t x, int32_t y)
{
    return (int32_t)(((int64_t)x * (int64_t)y) >> 28);
}

static int32_t fixmul_dd(int32_t a, int32_t b)
{
    return (int32_t)((((int64_t)a * (int64_t)b) >> 32) << 1);
}

static int32_t fixmuldiv2_dd(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * (int64_t)b) >> 32);
}

static void filter_up(uint8_t *row, const uint8_t *prev, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
        row[i] = (uint8_t)(row[i] + prev[i]);
}

int main(void)
{
    uint8_t row[4] = {1, 2, 3, 4};
    uint8_t prev[4] = {10, 20, 30, 40};
    char buf[8] = "abcdef";

    expect_eq_i64("mad_mul", mad_mul(0x10000000, 0x10000000), 0x10000000);
    expect_eq_i64("mad_mul_neg", mad_mul(-0x10000000, 0x08000000), -0x08000000);
    expect_eq_i64("fixmuldiv2", fixmuldiv2_dd(0x40000000, 0x40000000), 0x10000000);
    expect_eq_i64("fixmul", fixmul_dd(0x40000000, 0x40000000), 0x20000000);
    expect_eq_i64("fixmul_shift_lsb", fixmul_dd(3, 5) & 1, 0);

    filter_up(row, prev, 4);
    expect_eq_i64("png_up0", row[0], 11);
    expect_eq_i64("png_up3", row[3], 44);

    memmove(buf + 1, buf, 5);
    expect_eq_i64("memmove", memcmp(buf, "aabcde", 6), 0);

    if (failures) {
        printf("%d checks failed\n", failures);
        return 1;
    }
    printf("all checks passed\n");
    return 0;
}
