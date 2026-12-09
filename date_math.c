#include "date_math.h"

#include <inttypes.h>
#include <stdio.h>

bool date_is_leap(int year) {
	return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int date_days_in_month(int year, int month) {
	static const int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	if (month < 1 || month > 12) {
		return 0;
	}
	if (month == 2 && date_is_leap(year)) {
		return 29;
	}
	return dim[month - 1];
}

/*
 * Howard Hinnant's civil-from-days / days-from-civil algorithms.
 * Exact for all proleptic Gregorian dates, including negative years.
 */
int64_t date_to_days(Date d) {
	int64_t y = (int64_t)d.year - (d.month <= 2 ? 1 : 0);
	int64_t era = (y >= 0 ? y : y - 399) / 400;
	int64_t yoe = y - era * 400;
	int64_t doy = (153 * (d.month + (d.month > 2 ? -3 : 9)) + 2) / 5 + d.day - 1;
	int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

Date date_from_days(int64_t days_since_epoch) {
	int64_t z = days_since_epoch + 719468;
	int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	int64_t doe = z - era * 146097;
	int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t y = yoe + era * 400;
	int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	int64_t mp = (5 * doy + 2) / 153;
	int day = (int)(doy - (153 * mp + 2) / 5 + 1);
	int month = (int)(mp + (mp < 10 ? 3 : -9));
	y += (month <= 2 ? 1 : 0);
	return (Date){ .year = (int)y, .month = month, .day = day };
}

int date_day_of_week(Date d) {
	/* 1970-01-01 was Thursday (4). */
	int w = (int)((date_to_days(d) + 4) % 7);
	return w < 0 ? w + 7 : w;
}

int date_compare(Date a, Date b) {
	if (a.year != b.year) {
		return a.year > b.year ? 1 : -1;
	}
	if (a.month != b.month) {
		return a.month > b.month ? 1 : -1;
	}
	if (a.day != b.day) {
		return a.day > b.day ? 1 : -1;
	}
	return 0;
}

static Date date_add_months(Date d, int64_t delta_months) {
	int64_t total = (int64_t)d.year * 12 + (d.month - 1) + delta_months;
	int64_t new_year = total >= 0 ? total / 12 : (total - 11) / 12;
	int new_month = (int)(total - new_year * 12) + 1;
	int max_day = date_days_in_month((int)new_year, new_month);
	int new_day = d.day > max_day ? max_day : d.day;
	return (Date){ .year = (int)new_year, .month = new_month, .day = new_day };
}

Date date_add(Date d, int years, int months, int days) {
	Date shifted = date_add_months(d, (int64_t)years * 12 + months);
	if (days == 0) {
		return shifted;
	}
	return date_from_days(date_to_days(shifted) + days);
}

DateDiff date_diff(Date a, Date b) {
	int cmp = date_compare(a, b);
	if (cmp == 0) {
		return (DateDiff){0, 0, 0, 0, 0};
	}
	if (cmp > 0) {
		Date tmp = a;
		a = b;
		b = tmp;
	}

	int64_t total_days = date_to_days(b) - date_to_days(a);
	int64_t total_months = (int64_t)(b.year - a.year) * 12 + (b.month - a.month);

	Date anchor = date_add_months(a, total_months);
	if (date_compare(anchor, b) > 0) {
		total_months--;
		anchor = date_add_months(a, total_months);
	}

	int rem_days = (int)(date_to_days(b) - date_to_days(anchor));
	return (DateDiff){
		.years = (int)(total_months / 12),
		.months = (int)(total_months % 12),
		.weeks = rem_days / 7,
		.days = rem_days % 7,
		.total_days = total_days,
	};
}

const char *date_ru_plural(int64_t n, const char *one, const char *few, const char *many) {
	int64_t abs_n = n < 0 ? -n : n;
	int64_t mod100 = abs_n % 100;
	int64_t mod10 = abs_n % 10;

	if (mod100 >= 11 && mod100 <= 14) {
		return many;
	}
	if (mod10 == 1) {
		return one;
	}
	if (mod10 >= 2 && mod10 <= 4) {
		return few;
	}
	return many;
}

void date_format_ru(Date d, char *buf, size_t buf_size) {
	static const char *const weekdays[7] = {
		"Воскресенье", "Понедельник", "Вторник", "Среда",
		"Четверг", "Пятница", "Суббота"
	};
	static const char *const months[12] = {
		"января", "февраля", "марта", "апреля",
		"мая", "июня", "июля", "августа",
		"сентября", "октября", "ноября", "декабря"
	};

	if (buf == NULL || buf_size == 0) {
		return;
	}
	if (d.month < 1 || d.month > 12) {
		snprintf(buf, buf_size, "Некорректная дата");
		return;
	}

	int dow = date_day_of_week(d);
	if (d.year > 0) {
		snprintf(buf, buf_size, "%s, %d %s %d",
			weekdays[dow], d.day, months[d.month - 1], d.year);
	} else {
		/* Astronomical year 0 = 1 г. до н. э., year -1 = 2 г. до н. э. */
		snprintf(buf, buf_size, "%s, %d %s %d г. до н. э.",
			weekdays[dow], d.day, months[d.month - 1], 1 - d.year);
	}
}

void date_diff_format_ru(DateDiff dd, char *buf, size_t buf_size) {
	if (buf == NULL || buf_size == 0) {
		return;
	}
	if (dd.total_days == 0) {
		snprintf(buf, buf_size, "Одинаковые даты\n(0 дней)");
		return;
	}

	snprintf(buf, buf_size,
		"%d %s, %d %s, %d %s, %d %s\n(%" PRId64 " %s)",
		dd.years, date_ru_plural(dd.years, "год", "года", "лет"),
		dd.months, date_ru_plural(dd.months, "месяц", "месяца", "месяцев"),
		dd.weeks, date_ru_plural(dd.weeks, "неделя", "недели", "недель"),
		dd.days, date_ru_plural(dd.days, "день", "дня", "дней"),
		dd.total_days, date_ru_plural(dd.total_days, "день", "дня", "дней"));
}
