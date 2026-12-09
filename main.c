#include "date_math.h"

#include <gtk/gtk.h>

enum {
	MODE_DIFF = 0,
	MODE_ADD_SUB = 1
};

typedef struct {
	GtkWidget *window;
	GtkWidget *mode_combo;
	GtkWidget *cal_from;
	GtkWidget *cal_to;
	GtkWidget *diff_box;
	GtkWidget *add_sub_box;
	GtkWidget *subtract_radio;
	GtkWidget *spin_years;
	GtkWidget *spin_months;
	GtkWidget *spin_days;
	GtkWidget *result_label;
	GtkTextBuffer *result_buffer;
} AppState;

static Date calendar_get_date(GtkCalendar *cal) {
	guint year = 0, month = 0, day = 0;
	gtk_calendar_get_date(cal, &year, &month, &day);
	return (Date){
		.year = (int)year,
		.month = (int)month + 1,
		.day = (int)day,
	};
}

static void calendar_set_date(GtkCalendar *cal, Date d) {
	gtk_calendar_select_month(cal, (guint)(d.month - 1), (guint)d.year);
	gtk_calendar_select_day(cal, (guint)d.day);
}

static Date today_local(void) {
	GDateTime *now = g_date_time_new_now_local();
	Date d = {
		.year = g_date_time_get_year(now),
		.month = g_date_time_get_month(now),
		.day = g_date_time_get_day_of_month(now),
	};
	g_date_time_unref(now);
	return d;
}

static void update_result(AppState *app) {
	char buf[256];
	int mode = gtk_combo_box_get_active(GTK_COMBO_BOX(app->mode_combo));

	if (mode == MODE_DIFF) {
		Date d1 = calendar_get_date(GTK_CALENDAR(app->cal_from));
		Date d2 = calendar_get_date(GTK_CALENDAR(app->cal_to));
		DateDiff dd = date_diff(d1, d2);
		date_diff_format_ru(dd, buf, sizeof(buf));
	} else {
		Date base = calendar_get_date(GTK_CALENDAR(app->cal_from));
		int years = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_years));
		int months = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_months));
		int days = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_days));

		if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->subtract_radio))) {
			years = -years;
			months = -months;
			days = -days;
		}

		Date result = date_add(base, years, months, days);
		date_format_ru(result, buf, sizeof(buf));
	}

	gtk_text_buffer_set_text(app->result_buffer, buf, -1);
}

static void on_mode_changed(GtkComboBox *combo, gpointer user_data) {
	AppState *app = user_data;
	int mode = gtk_combo_box_get_active(combo);

	if (mode == MODE_DIFF) {
		gtk_widget_show_all(app->diff_box);
		gtk_widget_hide(app->add_sub_box);
		gtk_label_set_text(GTK_LABEL(app->result_label), "Разница");
	} else {
		gtk_widget_show_all(app->add_sub_box);
		gtk_widget_hide(app->diff_box);
		gtk_label_set_text(GTK_LABEL(app->result_label), "Результат");
	}

	update_result(app);
}

static void on_calendar_changed(GtkCalendar *cal, gpointer user_data) {
	(void)cal;
	update_result(user_data);
}

static void on_radio_toggled(GtkToggleButton *button, gpointer user_data) {
	if (gtk_toggle_button_get_active(button)) {
		update_result(user_data);
	}
}

static void on_spin_changed(GtkSpinButton *spin, gpointer user_data) {
	(void)spin;
	update_result(user_data);
}

static void on_today_clicked(GtkButton *button, gpointer user_data) {
	(void)button;
	calendar_set_date(GTK_CALENDAR(user_data), today_local());
}

static void on_swap_clicked(GtkButton *button, gpointer user_data) {
	(void)button;
	AppState *app = user_data;
	Date d1 = calendar_get_date(GTK_CALENDAR(app->cal_from));
	Date d2 = calendar_get_date(GTK_CALENDAR(app->cal_to));
	calendar_set_date(GTK_CALENDAR(app->cal_from), d2);
	calendar_set_date(GTK_CALENDAR(app->cal_to), d1);
	update_result(app);
}

static void on_reset_clicked(GtkButton *button, gpointer user_data) {
	(void)button;
	AppState *app = user_data;
	gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_years), 0.0);
	gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_months), 0.0);
	gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->spin_days), 0.0);
	update_result(app);
}

static void on_copy_clicked(GtkButton *button, gpointer user_data) {
	(void)button;
	AppState *app = user_data;
	GtkTextIter start, end;
	gtk_text_buffer_get_bounds(app->result_buffer, &start, &end);
	gchar *text = gtk_text_buffer_get_text(app->result_buffer, &start, &end, FALSE);

	GtkClipboard *clipboard = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
	gtk_clipboard_set_text(clipboard, text, -1);
	g_free(text);
}

static GtkWidget *create_spin_column(const char *title, AppState *app, GtkWidget **out_spin) {
	GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
	GtkWidget *label = gtk_label_new(title);
	gtk_widget_set_halign(label, GTK_ALIGN_START);

	GtkWidget *spin = gtk_spin_button_new_with_range(0.0, 9999.0, 1.0);
	gtk_spin_button_set_digits(GTK_SPIN_BUTTON(spin), 0);
	gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin), TRUE);
	g_signal_connect(spin, "value-changed", G_CALLBACK(on_spin_changed), app);

	gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), spin, FALSE, FALSE, 0);

	*out_spin = spin;
	return vbox;
}

static GtkWidget *create_section_header(const char *title, GtkWidget **out_label) {
	GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
	GtkWidget *label = gtk_label_new(title);
	gtk_widget_set_halign(label, GTK_ALIGN_START);
	gtk_box_pack_start(GTK_BOX(hbox), label, TRUE, TRUE, 0);
	if (out_label != NULL) {
		*out_label = label;
	}
	return hbox;
}

static GtkWidget *create_calendar(AppState *app) {
	GtkWidget *cal = gtk_calendar_new();
	g_signal_connect(cal, "day-selected", G_CALLBACK(on_calendar_changed), app);
	g_signal_connect(cal, "month-changed", G_CALLBACK(on_calendar_changed), app);
	return cal;
}

static void build_ui(AppState *app) {
	app->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
	gtk_window_set_title(GTK_WINDOW(app->window), "Вычисление дат");
	gtk_window_set_default_size(GTK_WINDOW(app->window), 360, -1);
	gtk_window_set_resizable(GTK_WINDOW(app->window), FALSE);
	g_signal_connect(app->window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

	GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
	gtk_container_set_border_width(GTK_CONTAINER(vbox), 12);

	/* Mode selector */
	app->mode_combo = gtk_combo_box_text_new();
	gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->mode_combo),
		"Разница между датами");
	gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->mode_combo),
		"Добавить / вычесть годы, месяцы, дни");
	g_signal_connect(app->mode_combo, "changed", G_CALLBACK(on_mode_changed), app);
	gtk_box_pack_start(GTK_BOX(vbox), app->mode_combo, FALSE, FALSE, 0);

	/* "From" date */
	app->cal_from = create_calendar(app);
	GtkWidget *from_header = create_section_header("От", NULL);
	GtkWidget *today_from_btn = gtk_button_new_with_label("Сегодня");
	g_signal_connect(today_from_btn, "clicked", G_CALLBACK(on_today_clicked), app->cal_from);
	gtk_box_pack_end(GTK_BOX(from_header), today_from_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), from_header, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), app->cal_from, FALSE, FALSE, 0);

	/* Mode 1: Date difference */
	app->diff_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
	app->cal_to = create_calendar(app);
	GtkWidget *to_header = create_section_header("До", NULL);
	GtkWidget *today_to_btn = gtk_button_new_with_label("Сегодня");
	GtkWidget *swap_btn = gtk_button_new_with_label("⇄ Поменять");
	g_signal_connect(today_to_btn, "clicked", G_CALLBACK(on_today_clicked), app->cal_to);
	g_signal_connect(swap_btn, "clicked", G_CALLBACK(on_swap_clicked), app);
	gtk_box_pack_end(GTK_BOX(to_header), today_to_btn, FALSE, FALSE, 0);
	gtk_box_pack_end(GTK_BOX(to_header), swap_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(app->diff_box), to_header, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(app->diff_box), app->cal_to, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), app->diff_box, FALSE, FALSE, 0);

	/* Mode 2: Add / Subtract */
	app->add_sub_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

	GtkWidget *op_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
	GtkWidget *add_radio = gtk_radio_button_new_with_label(NULL, "Добавить");
	app->subtract_radio = gtk_radio_button_new_with_label_from_widget(
		GTK_RADIO_BUTTON(add_radio), "Вычесть");
	GtkWidget *reset_btn = gtk_button_new_with_label("Сбросить");
	g_signal_connect(add_radio, "toggled", G_CALLBACK(on_radio_toggled), app);
	g_signal_connect(app->subtract_radio, "toggled", G_CALLBACK(on_radio_toggled), app);
	g_signal_connect(reset_btn, "clicked", G_CALLBACK(on_reset_clicked), app);
	gtk_box_pack_start(GTK_BOX(op_box), add_radio, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(op_box), app->subtract_radio, FALSE, FALSE, 0);
	gtk_box_pack_end(GTK_BOX(op_box), reset_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(app->add_sub_box), op_box, FALSE, FALSE, 0);

	GtkWidget *spins_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
	gtk_box_set_homogeneous(GTK_BOX(spins_box), TRUE);
	gtk_box_pack_start(GTK_BOX(spins_box),
		create_spin_column("Годы", app, &app->spin_years), TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(spins_box),
		create_spin_column("Месяцы", app, &app->spin_months), TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(spins_box),
		create_spin_column("Дни", app, &app->spin_days), TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(app->add_sub_box), spins_box, FALSE, FALSE, 0);

	gtk_box_pack_start(GTK_BOX(vbox), app->add_sub_box, FALSE, FALSE, 0);

	/* Result section */
	GtkWidget *result_header = create_section_header("Разница", &app->result_label);
	GtkWidget *copy_btn = gtk_button_new_with_label("Копировать");
	g_signal_connect(copy_btn, "clicked", G_CALLBACK(on_copy_clicked), app);
	gtk_box_pack_end(GTK_BOX(result_header), copy_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox), result_header, FALSE, FALSE, 0);

	GtkWidget *frame = gtk_frame_new(NULL);
	gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_IN);
	GtkWidget *text_view = gtk_text_view_new();
	gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
	gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_view), FALSE);
	gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD_CHAR);
	gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_view), 8);
	gtk_text_view_set_right_margin(GTK_TEXT_VIEW(text_view), 8);
	gtk_text_view_set_top_margin(GTK_TEXT_VIEW(text_view), 6);
	gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(text_view), 6);
	app->result_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
	gtk_container_add(GTK_CONTAINER(frame), text_view);
	gtk_box_pack_start(GTK_BOX(vbox), frame, FALSE, FALSE, 0);

	gtk_container_add(GTK_CONTAINER(app->window), vbox);
	gtk_widget_show_all(app->window);
	gtk_combo_box_set_active(GTK_COMBO_BOX(app->mode_combo), MODE_DIFF);
}

int main(int argc, char *argv[]) {
	gtk_init(&argc, &argv);

	AppState app = {0};
	build_ui(&app);

	gtk_main();
	return 0;
}
