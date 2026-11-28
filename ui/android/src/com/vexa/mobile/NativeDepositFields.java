package com.vexa.mobile;

import android.view.View;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeDepositFields {
  final NativeForms forms;
  final LinearLayout body, maturitySection;
  final JSONObject edit;
  final NativeForms.Choice currency, payout, term, recipient;
  final EditText rate;
  final CheckBox replenish, withdraw, capitalize;
  final TextView first, maturity, maturityLabel, recipientHint;

  NativeDepositFields(NativeForms forms, LinearLayout parent, JSONObject edit, NativeForms.Choice currency) {
    this.forms = forms;
    this.edit = edit;
    this.currency = currency;
    body = NativeTheme.column(forms.c);
    NativeTheme.add(parent, body, -2);
    rate = forms.input(body, "Доходность, % годовых", edit == null ? "" : edit.optString("annualRateInput"), "Например, 13,5 %", false, 0);
    rate.setKeyListener(android.text.method.DigitsKeyListener.getInstance("0123456789.,% "));
    LinearLayout flags = NativeTheme.row(forms.c);
    NativeTheme.add(body, flags, -2);
    replenish = check(flags, "Пополнение", edit != null && edit.optBoolean("depositReplenishable"));
    withdraw = check(flags, "Снятие", edit != null && edit.optBoolean("depositWithdrawable"));
    capitalize = check(body, "Капитализация", edit == null || edit.optBoolean("depositCapitalized", true));
    payout = forms.new Choice(body, "Выплата процентов",
        forms.options("Ежедневно", "Ежемесячно", "Ежеквартально", "Ежегодно", "В конце срока"),
        String.valueOf(edit == null ? 1 : edit.optInt("depositPayout", 1)));
    term = forms.new Choice(body, "Срок вклада",
        forms.options("Конкретная дата", "1 месяц", "3 месяца", "6 месяцев", "1 год", "3 года", "Бессрочный"),
        edit == null ? "2" : edit.optString("depositMaturityDate").isEmpty() ? "6" : "0");
    maturitySection = NativeTheme.column(forms.c);
    NativeTheme.add(body, maturitySection, -2);
    maturityLabel = forms.label(maturitySection, "Дата завершения");
    maturity = forms.dateField(maturitySection, "Дата завершения", edit == null ? defaults().optString("maturity") : edit.optString("depositMaturityDate"), NativeApp.string("savingsToday"));
    forms.label(body, "Первая выплата процентов");
    first = forms.dateField(body, "Первая выплата процентов", edit == null ? defaults().optString("first") : edit.optString("depositFirstDate"), NativeApp.string("savingsToday"));
    NativeTheme.add(body, NativeTheme.text(forms.c,
        "Первая выплата — за полный период выбранной частоты, независимо от даты добавления вклада.",
        12, "Arimo", NativeTheme.MUTED), -2);
    recipient = forms.new Choice(body, "Счёт для получения процентов", recipients(), edit == null ? "" : edit.optString("depositRecipientId"));
    if (edit == null) recipient.source(recipients());
    recipientHint = NativeTheme.text(forms.c, "Сначала добавьте фиатный счёт в валюте вклада.", 12, "Arimo", NativeTheme.ACCENT);
    NativeTheme.add(body, recipientHint, -2);
    payout.changed = () -> { setDate(first, defaults().optString("first")); refresh(); };
    term.changed = () -> {
      if (!term.id.equals("0")) setDate(maturity, defaults().optString("maturity"));
      refresh();
    };
    capitalize.setOnCheckedChangeListener((button, checked) -> refresh());
    payout.enabled(edit == null);
    term.enabled(edit == null);
    recipient.enabled(edit == null);
    maturity.addTextChangedListener(new android.text.TextWatcher() {
      public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
      public void onTextChanged(CharSequence s, int start, int before, int count) { refresh(); }
      public void afterTextChanged(android.text.Editable value) {}
    });
    refresh();
  }

  CheckBox check(LinearLayout parent, String text, boolean checked) {
    CheckBox box = new CheckBox(forms.c);
    box.setText(text);
    box.setChecked(checked);
    box.setEnabled(edit == null);
    box.setTextColor(NativeTheme.INK);
    box.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
    box.setTypeface(NativeTheme.font(forms.c, "Arimo", false));
    box.setButtonTintList(android.content.res.ColorStateList.valueOf(NativeTheme.INK));
    if (parent.getOrientation() == LinearLayout.HORIZONTAL)
      parent.addView(box, new LinearLayout.LayoutParams(0, NativeTheme.dp(forms.c, 44), 1));
    else NativeTheme.add(parent, box, 44);
    return box;
  }
  JSONObject defaults() {
    JSONObject all = NativeApp.state().optJSONObject("depositDefaults");
    JSONObject value = all == null ? null : all.optJSONObject(payout.id + ":" + term.id);
    return value == null ? new JSONObject() : value;
  }
  JSONArray recipients() {
    JSONObject all = NativeApp.state().optJSONObject("depositRecipients");
    JSONArray value = all == null ? null : all.optJSONArray(currency.id);
    return value == null ? new JSONArray() : value;
  }
  void currencyChanged() { recipient.source(recipients()); refresh(); }
  void setDate(TextView field, String value) {
    field.setTag(value);
    field.setText(value.isEmpty() ? "Выберите дату" : value);
  }
  void refresh() {
    maturity.setEnabled(edit == null && term.id.equals("0"));
    maturitySection.setVisibility(term.id.equals("0") ? View.VISIBLE : View.GONE);
    first.setEnabled(edit == null && !payout.id.equals("4"));
    if (payout.id.equals("4")) setDate(first, String.valueOf(maturity.getTag()));
    recipient.wrapper.setVisibility(capitalize.isChecked() ? View.GONE : View.VISIBLE);
    recipientHint.setVisibility(!capitalize.isChecked() && recipient.values.length() == 0 ? View.VISIBLE : View.GONE);
  }
  void submit(NativeForms.Sheet sheet, String name, String amount) {
    sheet.send(edit == null ? "createDepositAccount" : "updateDepositAccount", NativeApp.data(
        "id", edit == null ? "" : edit.optString("id"), "name", name, "currency", currency.id,
        "amount", amount, "rate", rate.getText().toString(), "payout", Integer.parseInt(payout.id),
        "replenish", replenish.isChecked(), "withdraw", withdraw.isChecked(), "capitalize", capitalize.isChecked(),
        "recipient", recipient.id, "first", first.getTag(), "term", Integer.parseInt(term.id), "maturity", maturity.getTag()));
  }
}
