package com.vexa.mobile;

import android.content.Context;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.View;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeOperationDialog {
  final NativeForms forms;
  final NativeApp app;
  final Context c;
  final JSONObject edit;
  final NativeForms.Sheet sheet;
  int type;
  final NativeForms.Choice account, secondary;
  final TextView[] types = new TextView[3];
  final TextView date, currency, categoryHelp;
  final EditText amount, description;
  final NativeRuler ruler;
  final TextView swap;
  String defaultDate;

  NativeOperationDialog(NativeForms forms, JSONObject edit) {
    this.forms = forms;
    this.app = forms.app;
    this.c = forms.c;
    this.edit = edit;
    if (edit == null) NativeApp.send("snapshot");
    defaultDate = NativeApp.string("today");
    type = edit == null ? 1 : edit.optInt("type");
    sheet = forms.new Sheet(edit == null ? "Операция" : "Редактировать операцию", true);
    LinearLayout body = sheet.body;
    LinearLayout buttons = NativeTheme.row(c);
    int inset = NativeTheme.dp(c, 4);
    buttons.setPadding(inset, inset, inset, inset);
    buttons.setBackground(NativeTheme.rounded(c, NativeTheme.SOFT, 0, 24));
    buttons.setClipChildren(false);
    NativeTheme.add(body, buttons, 48);
    String[] labels = {"Расход", "Перевод", "Доход"};
    int[] values = {1, 2, 0};
    for (int i = 0; i < 3; i++) {
      final int value = values[i];
      types[i] = NativeTheme.button(c, labels[i], () -> selectType(value));
      LinearLayout.LayoutParams tab = new LinearLayout.LayoutParams(0, -1, 1);
      if (i > 0) tab.leftMargin = NativeTheme.dp(c, 3);
      buttons.addView(types[i], tab);
    }
    NativeTheme.gap(body, 10);
    LinearLayout fields = NativeTheme.row(c);
    fields.setGravity(Gravity.BOTTOM);
    NativeTheme.add(body, fields, -2);
    LinearLayout left = NativeTheme.column(c), right = NativeTheme.column(c);
    fields.addView(left, new LinearLayout.LayoutParams(0, -2, 1));
    swap = NativeTheme.button(c, "⇄", this::swapAccounts);
    swap.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 22);
    swap.setContentDescription("Поменять счета местами");
    NativeTheme.round(swap, false);
    fields.addView(swap, NativeTheme.lp(NativeTheme.dp(c, 44), NativeTheme.dp(c, 44)));
    LinearLayout.LayoutParams rightParams = new LinearLayout.LayoutParams(0, -2, 1);
    rightParams.leftMargin = NativeTheme.dp(c, 7);
    fields.addView(right, rightParams);
    account =
        forms
        .new Choice(
            left,
            "Счёт",
            NativeApp.array("accountsModel"),
            edit == null ? NativeApp.string("suggestedAccountId") : edit.optString("accountId"));
    if (account.find(account.id) == null) account.id = NativeForms.first(account.values);
    account.render();
    secondary =
        forms
        .new Choice(
            right,
            type == 2 ? "Куда" : "Категория",
            secondaryRows(),
            edit == null ? NativeForms.first(secondaryRows()) : edit.optString("secondaryId"));
    account.changed = this::refresh;
    secondary.changed = this::refresh;
    categoryHelp =
        NativeTheme.text(
            c, "Добавьте категорию на вкладке «Категории».", 12, "Arimo", NativeTheme.MUTED);
    NativeTheme.add(body, categoryHelp, -2);
    NativeTheme.gap(body, 10);
    forms.label(body, "Дата");
    date =
        forms.dateField(
            body,
            "Дата операции",
            edit == null ? NativeApp.string("today") : edit.optString("dateText"),
            NativeApp.string("today"));
    NativeTheme.gap(body, 10);
    forms.label(body, "Сумма");
    FrameLayout amountRow = new FrameLayout(c);
    NativeTheme.add(body, amountRow, 64);
    amount =
        NativeTheme.edit(
            c, "Сумма", edit == null ? "" : edit.optString("amountInput"), "0", true, 0);
    // Явно задаём цифровую клавиатуру, сохраняя обработчик точки и запятой.
    amount.setRawInputType(android.text.InputType.TYPE_CLASS_NUMBER
        | android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);
    if (android.os.Build.VERSION.SDK_INT >= 26) {
      amount.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);
      amount.setAutofillHints((String[]) null);
      amount.setImeOptions(amount.getImeOptions()
          | android.view.inputmethod.EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
    }
    amount.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 40);
    amount.setTypeface(NativeTheme.font(c, "PTSerif", false));
    amount.setGravity(Gravity.CENTER);
    amount.setPadding(NativeTheme.dp(c, 36), 0, NativeTheme.dp(c, 36), 0);
    amountRow.addView(amount, new FrameLayout.LayoutParams(-1, -1));
    currency = NativeTheme.text(c, "", 18, "Arimo", NativeTheme.MUTED);
    amountRow.addView(
        currency, new FrameLayout.LayoutParams(NativeTheme.dp(c, 26), -1, Gravity.RIGHT));
    NativeTheme.line(body, NativeTheme.INK);
    ruler =
        new NativeRuler(
            c,
            value -> {
              amount.setText(value);
              amount.setSelection(amount.length());
            });
    NativeTheme.add(body, ruler, 46);
    NativeTheme.gap(body, 10);
    description =
        forms.input(
            body, "Описание", edit == null ? "" : edit.optString("descriptionText"), "", false, 50);
    amount.addTextChangedListener(
        new TextWatcher() {
          public void beforeTextChanged(CharSequence s, int start, int count, int after) {}

          public void onTextChanged(CharSequence s, int start, int before, int count) {
            ruler.align(s.toString());
          }

          public void afterTextChanged(Editable e) {}
        });
    sheet.actions(
        "",
        NativeTheme.ACCENT,
        false,
        () ->
            sheet.send(
                edit != null
                    ? "updateOperation"
                    : type == 0 ? "income" : type == 1 ? "expense" : "transfer",
                NativeApp.data(
                    "id",
                    edit == null ? "" : edit.optString("id"),
                    "type",
                    type,
                    "accountId",
                    account.id,
                    "secondaryId",
                    secondary.id,
                    "amount",
                    amount.getText().toString(),
                    "date",
                    date.getTag(),
                    "description",
                    description.getText().toString())));
    sheet.refresh = this::refresh;
    refresh();
    sheet.show();
    if (edit == null) sheet.focus(amount);
  }

  void swapAccounts() {
    String a = account.id;
    account.id = secondary.id;
    secondary.id = a;
    account.render();
    secondary.render();
    refresh();
  }

  JSONArray secondaryRows() {
    return NativeApp.array(
        type == 2
            ? "accountsModel"
            : type == 0 ? "incomeCategoriesModel" : "expenseCategoriesModel");
  }

  void selectType(int value) {
    if (type == value) return;
    type = value;
    secondary.id =
        edit != null && edit.optInt("type") == type
            ? edit.optString("secondaryId")
            : NativeForms.first(secondaryRows());
    refresh();
  }

  void refresh() {
    if (edit == null && !defaultDate.equals(NativeApp.string("today"))) {
      String latest = NativeApp.string("today");
      if (defaultDate.equals(date.getTag())) {
        date.setTag(latest);
        date.setText(latest);
      }
      defaultDate = latest;
    }
    account.source(NativeApp.array("accountsModel"));
    secondary.source(secondaryRows());
    if (type == 2 && account.id.equals(secondary.id))
      for (int i = 0; i < secondary.values.length(); i++) {
        String id = secondary.values.optJSONObject(i).optString("id");
        if (!id.equals(account.id)) {
          secondary.id = id;
          secondary.render();
          break;
        }
      }
    swap.setVisibility(type == 2 ? View.VISIBLE : View.GONE);
    categoryHelp.setVisibility(
        type != 2 && secondary.values.length() == 0 ? View.VISIBLE : View.GONE);
    ((TextView) account.wrapper.getChildAt(0)).setText(type == 2 ? "Откуда" : "Счёт");
    ((TextView) secondary.wrapper.getChildAt(0)).setText(type == 2 ? "Куда" : "Категория");
    int[] values = {1, 2, 0};
    for (int i = 0; i < 3; i++) {
      NativeTheme.segment(types[i], type == values[i]);
      types[i].setEnabled(values[i] != 2 || NativeApp.flag("canTransfer"));
    }
    JSONObject selected = account.find(account.id);
    String code = selected == null ? "" : selected.optString("currencyCode");
    currency.setText(
        code.equals("RUB")
            ? "₽"
            : code.equals("USD") ? "$" : code.equals("EUR") ? "€" : code.equals("CNY") ? "¥" : "");
    ruler.step(type == 1 ? 50 : 500);
    ruler.align(amount.getText().toString());
    sheet.submit.setText(
        (edit != null
            ? "Сохранить"
            : type == 2 ? "Записать перевод" : type == 0 ? "Записать доход" : "Записать расход"));
    NativeTheme.filled(
        sheet.submit,
        type == 2 ? NativeTheme.INK : type == 0 ? NativeTheme.INCOME : NativeTheme.ACCENT);
    sheet.canSubmit(
        !account.id.isEmpty()
            && !secondary.id.isEmpty()
            && (type != 2 || !account.id.equals(secondary.id)));
    if (sheet.waiting()) sheet.busy(true);
  }
}
