#include "date_math.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_leap_and_days_in_month(void) {
	assert(date_is_leap(2000));
	assert(date_is_leap(2024));
	assert(!date_is_leap(1900));
	assert(!date_is_leap(2025));
	assert(date_is_leap(0));
	assert(date_is_leap(-4));
	assert(!date_is_leap(-100));
	assert(date_is_leap(-400));

	assert(date_days_in_month(2024, 2) == 29);
	assert(date_days_in_month(2025, 2) == 28);
	assert(date_days_in_month(2025, 1) == 31);
	assert(date_days_in_month(2025, 4) == 30);
	assert(date_days_in_month(2025, 12) == 31);
	assert(date_days_in_month(2025, 0) == 0);
	assert(date_days_in_month(2025, -1) == 0);
	assert(date_days_in_month(2025, 13) == 0);
}

static void test_epoch_roundtrip_and_dow(void) {
	Date epoch = {1970, 1, 1};
	assert(date_to_days(epoch) == 0);
	assert(date_day_of_week(epoch) == 4); /* Thursday */

	Date known = {2026, 12, 9};
	assert(date_day_of_week(known) == 3); /* Wednesday */

	Date y2k = {2000, 1, 1};
	assert(date_day_of_week(y2k) == 6); /* Saturday */

	Date pre_epoch = {1969, 12, 31};
	assert(date_to_days(pre_epoch) == -1);
	assert(date_day_of_week(pre_epoch) == 3); /* Wednesday */

	/* Roundtrip across wide range including negative years */
	for (int64_t z = -1000000; z <= 1000000; z += 97) {
		Date d = date_from_days(z);
		assert(date_to_days(d) == z);
		int dow = date_day_of_week(d);
		assert(dow >= 0 && dow <= 6);
	}
}

static void test_date_add_and_subtract(void) {
	/* Regression: subtracting 1..25 months from January (previously crashed on guint underflow) */
	Date jan = {2026, 1, 15};
	for (int m = 1; m <= 25; m++) {
		Date r = date_add(jan, 0, -m, 0);
		assert(r.month >= 1 && r.month <= 12);
		assert(r.day == 15);
	}

	Date r1 = date_add(jan, 0, -2, 0);
	assert(r1.year == 2025 && r1.month == 11 && r1.day == 15);

	Date r2 = date_add(jan, 0, -1, 0);
	assert(r2.year == 2025 && r2.month == 12 && r2.day == 15);

	/* End-of-month clamping */
	Date jan31 = {2025, 1, 31};
	Date feb28 = date_add(jan31, 0, 1, 0);
	assert(feb28.year == 2025 && feb28.month == 2 && feb28.day == 28);

	Date leap_jan31 = {2024, 1, 31};
	Date feb29 = date_add(leap_jan31, 0, 1, 0);
	assert(feb29.year == 2024 && feb29.month == 2 && feb29.day == 29);

	/* Adding days across year boundary */
	Date dec30 = {2025, 12, 30};
	Date next = date_add(dec30, 0, 0, 5);
	assert(next.year == 2026 && next.month == 1 && next.day == 4);

	/* Large subtraction into negative years */
	Date ancient = date_add((Date){2026, 12, 9}, -9999, -9999, -9999);
	assert(ancient.month >= 1 && ancient.month <= 12);
	assert(ancient.day >= 1 && ancient.day <= date_days_in_month(ancient.year, ancient.month));
	int dow = date_day_of_week(ancient);
	assert(dow >= 0 && dow <= 6);
}

static void test_date_diff_edge_cases(void) {
	/* Same date */
	DateDiff same = date_diff((Date){2025, 6, 15}, (Date){2025, 6, 15});
	assert(same.years == 0 && same.months == 0 && same.weeks == 0 &&
	       same.days == 0 && same.total_days == 0);

	/* Regression: 2025-01-31 -> 2025-03-01 previously produced -2 days */
	DateDiff d1 = date_diff((Date){2025, 1, 31}, (Date){2025, 3, 1});
	assert(d1.years == 0 && d1.months == 1 && d1.weeks == 0 &&
	       d1.days == 1 && d1.total_days == 29);

	/* Order independence */
	DateDiff d1_rev = date_diff((Date){2025, 3, 1}, (Date){2025, 1, 31});
	assert(d1_rev.years == d1.years && d1_rev.months == d1.months &&
	       d1_rev.weeks == d1.weeks && d1_rev.days == d1.days &&
	       d1_rev.total_days == d1.total_days);

	/* Leap year boundary: 2024-01-31 -> 2024-03-01 */
	DateDiff d2 = date_diff((Date){2024, 1, 31}, (Date){2024, 3, 1});
	assert(d2.years == 0 && d2.months == 1 && d2.weeks == 0 &&
	       d2.days == 1 && d2.total_days == 30);

	/* 2024-02-29 -> 2025-02-28 (1 year) and -> 2025-03-01 (1 year, 1 day) */
	DateDiff d3 = date_diff((Date){2024, 2, 29}, (Date){2025, 2, 28});
	assert(d3.years == 1 && d3.months == 0 && d3.weeks == 0 &&
	       d3.days == 0 && d3.total_days == 365);

	DateDiff d4 = date_diff((Date){2024, 2, 29}, (Date){2025, 3, 1});
	assert(d4.years == 1 && d4.months == 0 && d4.weeks == 0 &&
	       d4.days == 1 && d4.total_days == 366);

	/* Property test: date_add(a, dd.years, dd.months, dd.weeks*7 + dd.days) == b */
	int64_t start = date_to_days((Date){2024, 1, 1});
	int64_t end = date_to_days((Date){2025, 12, 31});
	for (int64_t a_z = start; a_z <= end; a_z += 13) {
		Date a = date_from_days(a_z);
		for (int64_t b_z = a_z; b_z <= end; b_z += 17) {
			Date b = date_from_days(b_z);
			DateDiff dd = date_diff(a, b);
			assert(dd.years >= 0);
			assert(dd.months >= 0 && dd.months <= 11);
			assert(dd.weeks >= 0 && dd.weeks <= 4);
			assert(dd.days >= 0 && dd.days <= 6);
			assert(dd.total_days == b_z - a_z);
			Date reconstructed = date_add(a, dd.years, dd.months, dd.weeks * 7 + dd.days);
			assert(date_compare(reconstructed, b) == 0);
		}
	}
}

static void test_formatting_and_plural(void) {
	assert(strcmp(date_ru_plural(0, "день", "дня", "дней"), "дней") == 0);
	assert(strcmp(date_ru_plural(1, "день", "дня", "дней"), "день") == 0);
	assert(strcmp(date_ru_plural(2, "день", "дня", "дней"), "дня") == 0);
	assert(strcmp(date_ru_plural(4, "день", "дня", "дней"), "дня") == 0);
	assert(strcmp(date_ru_plural(5, "день", "дня", "дней"), "дней") == 0);
	assert(strcmp(date_ru_plural(11, "день", "дня", "дней"), "дней") == 0);
	assert(strcmp(date_ru_plural(14, "день", "дня", "дней"), "дней") == 0);
	assert(strcmp(date_ru_plural(21, "день", "дня", "дней"), "день") == 0);
	assert(strcmp(date_ru_plural(22, "день", "дня", "дней"), "дня") == 0);
	assert(strcmp(date_ru_plural(111, "день", "дня", "дней"), "дней") == 0);

	char buf[128];
	date_format_ru((Date){2026, 12, 9}, buf, sizeof(buf));
	assert(strcmp(buf, "Среда, 9 декабря 2026") == 0);

	date_format_ru((Date){0, 1, 1}, buf, sizeof(buf));
	assert(strstr(buf, "1 г. до н. э.") != NULL);

	DateDiff same = {0, 0, 0, 0, 0};
	date_diff_format_ru(same, buf, sizeof(buf));
	assert(strcmp(buf, "Одинаковые даты\n(0 дней)") == 0);

	DateDiff dd = {1, 2, 3, 4, 450};
	date_diff_format_ru(dd, buf, sizeof(buf));
	assert(strcmp(buf, "1 год, 2 месяца, 3 недели, 4 дня\n(450 дней)") == 0);
}

int main(void) {
	test_leap_and_days_in_month();
	test_epoch_roundtrip_and_dow();
	test_date_add_and_subtract();
	test_date_diff_edge_cases();
	test_formatting_and_plural();

	printf("All date_math tests passed!\n");
	return 0;
}
