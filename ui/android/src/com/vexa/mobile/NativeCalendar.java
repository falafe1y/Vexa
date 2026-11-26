package com.vexa.mobile;

import android.view.Gravity;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.text.SimpleDateFormat;
import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.Locale;
import java.util.function.Consumer;

final class NativeCalendar {
  private final NativeForms forms;
  private final NativeForms.Sheet sheet;
  private final String selected, today;
  private final Consumer<String> picked;
  private final Calendar month = new GregorianCalendar();
  private final LinearLayout grid;
  private final TextView title, previous, next;
  private final SimpleDateFormat format = new SimpleDateFormat("dd.MM.yyyy", Locale.ROOT);

  NativeCalendar(
      NativeForms forms, String caption, String selected, String today, Consumer<String> picked) {
    this.forms = forms;
    this.selected = selected;
    this.today = today;
    this.picked = picked;
    format.setLenient(false);
    try {
      month.setTime(format.parse(selected));
    } catch (java.text.ParseException error) {
      month.setTime(new java.util.Date());
    }
    month.set(Calendar.DAY_OF_MONTH, 1);
    sheet = forms.new Sheet(caption, true);
    sheet.overlay.setBackgroundColor(0x42031528);
    LinearLayout header = NativeTheme.row(forms.c);
    NativeTheme.add(sheet.body, header, 44);
    previous =
        NativeTheme.iconButton(
            forms.c,
            "M14 6l-6 6 6 6",
            "Предыдущий месяц",
            () -> {
              month.add(Calendar.MONTH, -1);
              render();
            });
    previous.setContentDescription("Предыдущий месяц");
    header.addView(previous, NativeTheme.lp(NativeTheme.dp(forms.c, 44), -1));
    title = NativeTheme.text(forms.c, "", 17, "PTSerif", NativeTheme.INK);
    title.setGravity(Gravity.CENTER);
    header.addView(title, new LinearLayout.LayoutParams(0, -1, 1));
    next =
        NativeTheme.iconButton(
            forms.c,
            "M10 6l6 6-6 6",
            "Следующий месяц",
            () -> {
              month.add(Calendar.MONTH, 1);
              render();
            });
    next.setContentDescription("Следующий месяц");
    header.addView(next, NativeTheme.lp(NativeTheme.dp(forms.c, 44), -1));
    NativeTheme.gap(sheet.body, 10);
    LinearLayout week = NativeTheme.row(forms.c);
    NativeTheme.add(sheet.body, week, 26);
    for (String value : new String[] {"пн", "вт", "ср", "чт", "пт", "сб", "вс"}) {
      TextView day = NativeTheme.text(forms.c, value, 11, "Cousine", NativeTheme.MUTED);
      day.setGravity(Gravity.CENTER);
      week.addView(day, new LinearLayout.LayoutParams(0, -1, 1));
    }
    NativeTheme.line(sheet.body, NativeTheme.LINE);
    grid = NativeTheme.column(forms.c);
    NativeTheme.add(sheet.body, grid, 234);
    NativeTheme.line(sheet.body, NativeTheme.LINE);
    TextView now = NativeTheme.button(forms.c, "Сегодня", () -> choose(today));
    NativeTheme.outlined(now, false, NativeTheme.ACCENT);
    NativeTheme.add(sheet.body, now, 44);
    render();
    sheet.show();
  }

  private void choose(String value) {
    sheet.close();
    picked.accept(value);
  }

  private void render() {
    String value =
        new SimpleDateFormat("LLLL yyyy", Locale.forLanguageTag("ru-RU")).format(month.getTime());
    title.setText(Character.toUpperCase(value.charAt(0)) + value.substring(1));
    previous.setEnabled(month.get(Calendar.YEAR) > 1 || month.get(Calendar.MONTH) > 0);
    next.setEnabled(month.get(Calendar.YEAR) < 9999 || month.get(Calendar.MONTH) < 11);
    grid.removeAllViews();
    int offset = (month.get(Calendar.DAY_OF_WEEK) + 5) % 7;
    int days = month.getActualMaximum(Calendar.DAY_OF_MONTH);
    for (int row = 0; row < 6; row++) {
      LinearLayout line = NativeTheme.row(forms.c);
      grid.addView(line, new LinearLayout.LayoutParams(-1, 0, 1));
      for (int col = 0; col < 7; col++) {
        int day = row * 7 + col - offset + 1;
        Calendar date = (Calendar) month.clone();
        date.set(Calendar.DAY_OF_MONTH, Math.max(1, day));
        String text = format.format(date.getTime());
        TextView cell = NativeTheme.button(forms.c, String.valueOf(day), () -> choose(text));
        cell.setMinHeight(0);
        cell.setPadding(0, 0, 0, 0);
        cell.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 13);
        cell.setTypeface(NativeTheme.font(forms.c, "Cousine", false));
        cell.setContentDescription(text);
        boolean chosen = text.equals(selected);
        cell.setSelected(chosen);
        cell.setTextColor(
            chosen
                ? NativeTheme.SIDEBAR
                : text.equals(today) ? NativeTheme.ACCENT : NativeTheme.INK);
        cell.setBackground(
            NativeTheme.roundedBackground(forms.c, chosen ? NativeTheme.INK : 0, NativeTheme.SOFT, 0, 100));
        if (day < 1 || day > days) {
          cell.setVisibility(View.INVISIBLE);
          cell.setEnabled(false);
        }
        line.addView(cell, new LinearLayout.LayoutParams(0, -1, 1));
      }
    }
  }
}
