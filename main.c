#include <gtk/gtk.h>

//https://support.microsoft.com/ru-ru/windows/%D0%B2%D1%8B%D1%87%D0%B8%D1%81%D0%BB%D0%B5%D0%BD%D0%B8%D0%B5-%D0%BA%D0%BE%D0%BB%D0%B8%D1%87%D0%B5%D1%81%D1%82%D0%B2%D0%B0-%D0%B4%D0%BD%D0%B5%D0%B9-%D0%BC%D0%B5%D0%B6%D0%B4%D1%83-%D0%B4%D0%B0%D1%82%D0%B0%D0%BC%D0%B8-%D0%B2%D1%8B%D1%87%D0%B8%D1%81%D0%BB%D0%B5%D0%BD%D0%B8%D0%B5-%D0%B4%D0%B0%D1%82%D1%8B-%D0%B2-%D0%BF%D1%80%D0%BE%D1%88%D0%BB%D0%BE%D0%BC-%D0%B8%D0%BB%D0%B8-%D0%B2-%D0%B1%D1%83%D0%B4%D1%83%D1%89%D0%B5%D0%BC-c12972c8-1c93-a4e6-32d0-0067004faa43

typedef struct {
	int years;
	int months;
	int weeks;
	int days;
} DateDiff;

static int computeJD(int y, int m, int d) {
	if (m <= 2) {
		y--;
		m += 12;
	}
	int A = y / 100;
	int B = 2 - A + (A / 4);
	int X1 = 36525 * (y + 4716) / 100;
	int X2 = 306001 * (m + 1) / 10000;
	return ((X1 + X2 + d + B - 1524/*- 1524.5 */));
}

static void computeYMD(int JD, int *day, int *month, int *year){
	int Z, A, B, C, D, E, X1;

	Z = JD; //(int)((JD + 43200000)/86400000); == +=0.5 - мы их не вычитаем при формировании JD
	A = (int)((Z - 1867216.25)/36524.25);
	A = Z + 1 + A - (A/4);
	B = A + 1524;
	C = (int)((B - 122.1)/365.25);
	D = (36525*C)/100;
	E = (int)((B-D)/30.6001);
	X1 = (int)(30.6001*E);
	*day = B - D - X1;
	*month = E<14 ? E-1 : E-13;
	*year = (*month)>2 ? C - 4716 : C - 4715;
}

static int is_leap(int y) {
	return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int days_in_month(int y, int m) {
	if (m == 2 && is_leap(y))
		return 29;

	static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	return dim[m - 1];
}

static int day_of_week(int y, int m, int d) {
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
    // 0 = Sunday, 1 = Monday, ... 6 = Saturday
}

/* Число дней в календарном месяце, который непосредственно предшествует m2 в году y2 */
static int days_in_month_before(int y2, int m2) {
	if (m2 == 1)
		return days_in_month(y2 - 1, 12);
	return days_in_month(y2, m2 - 1);
}

/* <0 если a раньше b, 0 если равны, >0 если a позже b */
static int date_cmp(int ya, int ma, int da, int yb, int mb, int db) {
	if (ya != yb)
		return ya > yb ? 1 : -1;
	if (ma != mb)
		return ma > mb ? 1 : -1;
	if (da != db)
		return da > db ? 1 : -1;
	return 0;
}

DateDiff date_difference(int y1, int m1, int d1, int y2, int m2, int d2) {
	int ord = date_cmp(y1, m1, d1, y2, m2, d2);
	if (ord == 0)
		return (DateDiff){0, 0, 0, 0};
	if (ord > 0) {
		int t;

		t = y1;
		y1 = y2;
		y2 = t;

		t = m1;
		m1 = m2;
		m2 = t;

		t = d1;
		d1 = d2;
		d2 = t;
	}

	int y = y2 - y1;
	int m = m2 - m1;
	int d = d2 - d1;

	if (d < 0) {
		m--;
		d += days_in_month_before(y2, m2);
	}
	if (m < 0) {
		y--;
		m += 12;
	}

	return (DateDiff){y, m, d / 7, d % 7};
}

// GUI
GtkWidget *cal1, *cal2;
GtkTextBuffer *text_buffer;
GtkWidget *diff_box, *add_subtract_box;
GtkWidget *subtract_radio;
GtkWidget *gspin_button_y, *gspin_button_m, *gspin_button_d;
GtkWidget *combo_box;

static void changed_combo_box(GtkWidget *, gpointer) {
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(combo_box)) == 0) {
        gtk_widget_show_all(diff_box);
        gtk_widget_hide(add_subtract_box);
    } else {
        gtk_widget_show_all(add_subtract_box);
        gtk_widget_hide(diff_box);
    }
}

static void calculate_date(GtkWidget *, gpointer) {
    guint year, month, day;
    gtk_calendar_get_date(GTK_CALENDAR(cal1), &year, &month, &day);
    month++;

    int years = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gspin_button_y));
    int months = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gspin_button_m));
    int days = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gspin_button_d));

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(subtract_radio))) {
        years = -years;
        months = -months;
        days = -days;
    }

    year += years;

    int total_months = (month - 1) + months;
    year += total_months / 12;
    month = total_months % 12 + 1;

    if (month <= 0) {
        month += 12;
        year--;
    }

    if (day > days_in_month(year, month))
        day = days_in_month(year, month);

    computeYMD(computeJD(year, month, day)+days, &day, &month, &year);

	char buf[100];
	strftime(buf, sizeof(buf), "%A, %-d %B %Y", &(struct tm){
			.tm_year = year - 1900,
			.tm_mon = month - 1,
			.tm_mday = day,
			.tm_wday = day_of_week(year, month, day)
		});
    gtk_text_buffer_set_text(text_buffer, buf, -1);
}
static void day_selected() {
	if (gtk_combo_box_get_active(GTK_COMBO_BOX(combo_box)) == 1) {
		calculate_date(NULL, NULL);
		return;
	}
	guint year1, month1, day1;
	gtk_calendar_get_date(GTK_CALENDAR(cal1), &year1, &month1, &day1);
	month1++;
	int jd1 = computeJD(year1, month1, day1);

	guint year2, month2, day2;
	gtk_calendar_get_date(GTK_CALENDAR(cal2), &year2, &month2, &day2);
	month2++;
	int diff = computeJD(year2, month2, day2) - jd1;
	if (diff < 0)
		diff = -diff;

	DateDiff dd = date_difference(year1, month1, day1, year2, month2, day2);
	char buf[200];
	snprintf(buf, sizeof(buf),
		"%i %s, %i %s, %i %s, %i %s\n"
		"(%i %s)",
		dd.years, ((dd.years % 100 >= 11 && dd.years % 100 <= 14) || (dd.years % 10 == 0 || dd.years % 10 >= 5)) ? "лет" : (( dd.years % 10 == 1) ? "год" : "года"),
		dd.months, (dd.months == 1) ? "месяц" : ((dd.months == 0 || dd.months >= 5) ? "месяцев" : "месяца"),
		dd.weeks, (dd.weeks == 1) ? "неделя" : ((dd.weeks == 0) ? "недель" : "недели"),
		dd.days, (dd.days == 1) ? "день" : ((dd.days == 0 || dd.days >= 5) ? "дней" : "дня"),
		diff, ((diff % 100 >= 11 && diff % 100 <= 14) || (diff % 10 == 0 || diff % 10 >= 5) ? "дней" : ((diff % 10 == 1) ? "день" : "дня")));
	gtk_text_buffer_set_text(text_buffer, buf, -1);
}

int main(int argc, char *argv[]) {
	gtk_init(&argc, &argv);

	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
		gtk_window_set_title(GTK_WINDOW(window), "Вычисление дат");
		gtk_window_set_default_size(GTK_WINDOW(window), 350, -1);
		gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
		g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
		GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
			combo_box = gtk_combo_box_text_new();
				gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_box), "Разница между датами");
				gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_box), "Добавить/вычесть годы/месяцы/дни");
				g_signal_connect(combo_box, "changed", G_CALLBACK(changed_combo_box), NULL);
			gtk_box_pack_start(GTK_BOX(vbox), combo_box, FALSE, FALSE, 0);
			gtk_box_pack_start(GTK_BOX(vbox), gtk_label_new("От"), FALSE, FALSE, 0);
			cal1 = gtk_calendar_new();
				g_signal_connect(cal1, "day-selected", G_CALLBACK(day_selected), NULL);
			gtk_box_pack_start(GTK_BOX(vbox), cal1, FALSE, FALSE, 0);
			diff_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

				gtk_box_pack_start(GTK_BOX(diff_box), gtk_label_new("\nДо"), FALSE, FALSE, 0);
				cal2 = gtk_calendar_new();
					g_signal_connect(cal2, "day-selected", G_CALLBACK(day_selected), NULL);
				gtk_box_pack_start(GTK_BOX(diff_box), cal2, FALSE, FALSE, 0);

				gtk_box_pack_start(GTK_BOX(diff_box), gtk_label_new("\nОтличие"), FALSE, FALSE, 0);
			gtk_box_pack_start(GTK_BOX(vbox), diff_box, FALSE, FALSE, 0);
			add_subtract_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
				
				GtkWidget *gbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 50);
					GtkWidget *add_radio = gtk_radio_button_new_with_label(NULL, "Добавить");
					g_signal_connect(add_radio, "toggled", G_CALLBACK(calculate_date), NULL);
					subtract_radio = gtk_radio_button_new_with_label(gtk_radio_button_get_group(GTK_RADIO_BUTTON(add_radio)), "Вычесть");
					g_signal_connect(subtract_radio, "toggled", G_CALLBACK(calculate_date), NULL);
					gtk_box_pack_start(GTK_BOX(gbox), add_radio, FALSE, FALSE, 0);
					gtk_box_pack_start(GTK_BOX(gbox), subtract_radio, FALSE, FALSE, 0);
				gtk_box_pack_start(GTK_BOX(add_subtract_box), gbox, FALSE, FALSE, 0);

				GtkWidget *gbox_y_m_d = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 50);
					GtkWidget *vbox_y = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
						gtk_box_pack_start(GTK_BOX(vbox_y), gtk_label_new("Годы"), FALSE, FALSE, 0);
						gspin_button_y = gtk_spin_button_new_with_range(0.0, 9999.0, 1.0);
							gtk_spin_button_set_digits(GTK_SPIN_BUTTON(gspin_button_y), 0);
							gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(gspin_button_y), TRUE);
							g_signal_connect(gspin_button_y, "value_changed", G_CALLBACK(calculate_date), NULL);
						gtk_box_pack_start(GTK_BOX(vbox_y), gspin_button_y, FALSE, FALSE, 0);
					GtkWidget *vbox_m = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
						gtk_box_pack_start(GTK_BOX(vbox_m), gtk_label_new("Месяцы"), FALSE, FALSE, 0);
							gspin_button_m = gtk_spin_button_new_with_range(0.0, 9999.0, 1.0);
                                                		gtk_spin_button_set_digits(GTK_SPIN_BUTTON(gspin_button_m), 0);
                                                		gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(gspin_button_m), TRUE);
								g_signal_connect(gspin_button_m, "value_changed", G_CALLBACK(calculate_date), NULL);
							gtk_box_pack_start(GTK_BOX(vbox_m), gspin_button_m, FALSE, FALSE, 0);
					GtkWidget *vbox_d = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
						gtk_box_pack_start(GTK_BOX(vbox_d), gtk_label_new("Дни"), FALSE, FALSE, 0);
						gspin_button_d = gtk_spin_button_new_with_range(0.0, 9999.0, 1.0);
                                                	gtk_spin_button_set_digits(GTK_SPIN_BUTTON(gspin_button_d), 0);
                                                	gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(gspin_button_d), TRUE);
							g_signal_connect(gspin_button_d, "value_changed", G_CALLBACK(calculate_date), NULL);
						gtk_box_pack_start(GTK_BOX(vbox_d), gspin_button_d, FALSE, FALSE, 0);

					gtk_box_pack_start(GTK_BOX(gbox_y_m_d), vbox_y, FALSE, FALSE, 0);
					gtk_box_pack_start(GTK_BOX(gbox_y_m_d), vbox_m, FALSE, FALSE, 0);
					gtk_box_pack_start(GTK_BOX(gbox_y_m_d), vbox_d, FALSE, FALSE, 0);

				gtk_box_pack_start(GTK_BOX(add_subtract_box), gbox_y_m_d, FALSE, FALSE, 0);

				gtk_box_pack_start(GTK_BOX(add_subtract_box), gtk_label_new("\nДата:"), FALSE, FALSE, 0);
				
			gtk_box_pack_start(GTK_BOX(vbox), add_subtract_box, FALSE, FALSE, 0);
			GtkWidget *text_view = gtk_text_view_new();
				gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
				text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
			gtk_box_pack_start(GTK_BOX(vbox), text_view, FALSE, FALSE, 0);

		gtk_container_add (GTK_CONTAINER (window), vbox);
	gtk_widget_show_all(window);
	gtk_combo_box_set_active(GTK_COMBO_BOX(combo_box), 0);
	gtk_main();

	return 0;
}
