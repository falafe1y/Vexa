package com.vexa.mobile;

import android.content.Context;
import android.view.View;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeAccountDialog {
  final NativeForms forms;
  final NativeApp app;
  final Context c;
  final NativeForms.Sheet sheet;
  final JSONObject edit;
  final boolean investment;
  final NativeDepositFields deposit;
  final EditText name, amount, limit, rate, day;
  final NativeForms.Choice type, currency, payout, basis;
  final CheckBox includeDebt;
  final LinearLayout credit, terms, paymentDay;
  final TextView amountLabel, date;

  NativeAccountDialog(NativeForms forms, JSONObject edit) {
    this.forms = forms;
    this.app = forms.app;
    this.c = forms.c;
    this.edit = edit;
    investment =
        edit == null ? NativeApp.state().optInt("selectedAsset") == 1 : (edit.optInt("type") == 3 || edit.optInt("type") == 4);
    sheet = forms.new Sheet(edit == null ? "Новый счёт" : "Редактировать счёт", true);
    LinearLayout body = sheet.body;
    name =
        forms.input(
            body,
            "Название",
            edit == null ? "" : edit.optString("name"),
            "Например, Наличные",
            false,
            0);
    LinearLayout fields = NativeTheme.row(c);
    NativeTheme.add(body, fields, -2);
    LinearLayout left = NativeTheme.column(c), right = NativeTheme.column(c);
    fields.addView(left, new LinearLayout.LayoutParams(0, -2, 1));
    LinearLayout.LayoutParams r = new LinearLayout.LayoutParams(0, -2, 1);
    r.leftMargin = NativeTheme.dp(c, 8);
    fields.addView(right, r);
    type =
        forms
        .new Choice(
            left,
            "Тип счёта",
            investment
                ? new JSONArray().put(NativeApp.data("id", "3", "name", "Накопительный счёт")).put(NativeApp.data("id", "4", "name", "Вклад"))
                : forms.options("Наличные", "Дебетовая карта", "Кредитная карта"),
            edit != null ? String.valueOf(edit.optInt("type")) : investment ? "3" : "0");
    type.enabled(!(investment && edit != null));
    currency =
        forms
        .new Choice(
            right,
            "Валюта",
            forms.currencies(),
            edit == null ? NativeApp.string("baseCurrencyCode") : edit.optString("currencyCode"));
    currency.enabled(!(investment && edit != null));
    NativeTheme.gap(body, 8);
    amountLabel = NativeTheme.text(c, "Начальный остаток", 13, "Arimo", NativeTheme.MUTED);
    NativeTheme.add(body, amountLabel, -2);
    NativeTheme.gap(body, 4);
    amount =
        NativeTheme.edit(
            c,
            "Начальный остаток",
            edit == null ? "0" : edit.optString("openingInput"),
            "0,00",
            true,
            0);
    NativeTheme.add(body, NativeTheme.underlined(c, amount), -2);
    NativeTheme.gap(body, 8);
    credit = NativeTheme.column(c);
    NativeTheme.add(body, credit, -2);
    limit =
        forms.input(
            credit,
            "Кредитный лимит",
            edit == null ? "0" : edit.optString("limitInput"),
            "Например, 100000",
            true,
            0);
    includeDebt = new CheckBox(c);
    includeDebt.setText("Учитывать долг в общем остатке");
    includeDebt.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
    includeDebt.setTypeface(NativeTheme.font(c, "Arimo", false));
    includeDebt.setTextColor(NativeTheme.INK);
    includeDebt.setButtonTintList(android.content.res.ColorStateList.valueOf(NativeTheme.INK));
    includeDebt.setChecked(edit == null || edit.optBoolean("includeDebtInTotal", true));
    NativeTheme.add(credit, includeDebt, 48);
    terms = NativeTheme.column(c);
    NativeTheme.add(body, terms, -2);
    rate =
        forms.input(
            terms,
            "Доходность, % годовых",
            edit == null ? "" : edit.optString("annualRateInput"),
            "Например, 13,5 %",
            false,
            0);
    rate.setKeyListener(android.text.method.DigitsKeyListener.getInstance("0123456789.,% "));
    payout =
        forms
        .new Choice(
            terms,
            "Выплата процентов",
            forms.options("Каждый день", "Раз в месяц"),
            String.valueOf(edit == null ? 0 : edit.optInt("savingsPayout")));
    payout.enabled(edit == null);
    basis =
        forms
        .new Choice(
            terms,
            "Расчёт процентов",
            forms.options("Минимум каждого дня", "Минимум за весь период"),
            String.valueOf(edit == null ? 0 : edit.optInt("savingsBasis")));
    basis.enabled(edit == null);
    forms.label(terms, "Начало расчёта");
    date =
        forms.dateField(
            terms,
            "Начало расчёта",
            edit == null ? NativeApp.string("savingsToday") : edit.optString("savingsStartDate"),
            NativeApp.string("savingsToday"));
    date.setEnabled(edit == null);
    paymentDay = NativeTheme.column(c);
    NativeTheme.add(terms, paymentDay, -2);
    day =
        forms.input(
            paymentDay,
            "День выплаты",
            String.valueOf(
                edit == null
                    ? NativeApp.state().optInt("savingsPaymentDay", 1)
                    : edit.optInt("savingsPaymentDay", 1)),
            "1–31",
            true,
            2);
    day.setEnabled(edit == null);
    deposit = new NativeDepositFields(forms, body, edit, currency);
    currency.changed = deposit::currencyChanged;
    type.changed = this::refresh;
    payout.changed =
        () -> {
          if (payout.id.equals("0")) {
            basis.id = "0";
            basis.render();
          }
          refresh();
        };
    sheet.actions(
        edit == null ? "Добавить счёт" : "Сохранить",
        NativeTheme.ACCENT,
        false,
        () -> {
          if (type.id.equals("4")) {
            deposit.submit(sheet, name.getText().toString(), amount.getText().toString());
            return;
          }
          int dayNumber;
          try {
            dayNumber = Integer.parseInt(day.getText().toString());
          } catch (NumberFormatException error) {
            dayNumber = 0;
          }
          if (isSavings() && (dayNumber < 1 || dayNumber > 31)) {
            sheet.error.setText("Укажите день выплаты от 1 до 31");
            sheet.error.setVisibility(View.VISIBLE);
            return;
          }
          sheet.send(
              isSavings()
                  ? edit == null ? "createSavingsAccount" : "updateSavingsAccount"
                  : edit == null ? "createAccount" : "updateAccount",
              NativeApp.data(
                  "id",
                  edit == null ? "" : edit.optString("id"),
                  "name",
                  name.getText().toString(),
                  "type",
                  Integer.parseInt(type.id),
                  "currency",
                  currency.id,
                  "amount",
                  amount.getText().toString(),
                  "limit",
                  type.id.equals("2") ? limit.getText().toString() : "0",
                  "includeDebt",
                  includeDebt.isChecked(),
                  "rate",
                  rate.getText().toString(),
                  "payout",
                  Integer.parseInt(payout.id),
                  "basis",
                  Integer.parseInt(basis.id),
                  "date",
                  date.getTag(),
                  "day",
                  dayNumber));
        });
    NativeForms.labelStyle(name, 14, NativeTheme.MUTED);
    NativeForms.labelStyle(limit, 14, NativeTheme.MUTED);
    for (NativeForms.Choice choice : new NativeForms.Choice[] {type, currency}) {
      choice.caption.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
      choice.caption.setTextColor(NativeTheme.MUTED);
    }
    for (NativeForms.Choice choice : new NativeForms.Choice[] {payout, basis}) {
      choice.caption.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
      choice.field.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 16);
    }
    NativeForms.labelStyle(rate, 14, NativeTheme.MUTED);
    NativeForms.labelStyle(day, 14, NativeTheme.MUTED);
    rate.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 16);
    day.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 16);
    amountLabel.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
    amountLabel.setTextColor(NativeTheme.MUTED);
    refresh();
    sheet.show();
    sheet.focus(name);
  }

  boolean isSavings() { return type.id.equals("3"); }

  void refresh() {
    deposit.body.setVisibility(type.id.equals("4") ? View.VISIBLE : View.GONE);
    amount.setEnabled(!(edit != null && type.id.equals("4")));
    boolean isCredit = type.id.equals("2");
    credit.setVisibility(isCredit ? View.VISIBLE : View.GONE);
    terms.setVisibility(isSavings() ? View.VISIBLE : View.GONE);
    amountLabel.setText(
        isCredit ? "Доступный остаток по кредитке" : type.id.equals("4") ? "Сумма вклада" : isSavings() ? "Сумма" : "Начальный остаток");
    boolean monthly = payout.id.equals("1");
    basis.wrapper.setVisibility(monthly ? View.VISIBLE : View.GONE);
    paymentDay.setVisibility(monthly ? View.VISIBLE : View.GONE);
  }
}
