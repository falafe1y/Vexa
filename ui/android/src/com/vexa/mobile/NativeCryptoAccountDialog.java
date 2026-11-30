package com.vexa.mobile;

import android.text.InputType;
import android.text.method.PasswordTransformationMethod;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;
import android.widget.LinearLayout;
import org.json.JSONArray;

final class NativeCryptoAccountDialog {
  NativeCryptoAccountDialog(NativeForms forms) {
    NativeForms.Sheet sheet = forms.new Sheet("Новый счёт", true);
    LinearLayout body = sheet.body;
    EditText name = forms.input(body, "Название", "", "Название счёта", false, 0);
    NativeForms.Choice type = forms.new Choice(body, "Тип счёта",
        new JSONArray().put(NativeApp.data("id", "bybit", "name", "Bybit")), "bybit");
    NativeTheme.gap(body, 8);
    EditText key = forms.input(body, "Ключ", "", "Ключ", false, 0);
    credentialsField(key, false);
    EditText secret = forms.input(body, "Секрет", "", "Секрет", false, 0);
    credentialsField(secret, true);
    sheet.actions("Добавить счёт", NativeTheme.ACCENT, false, () -> {
      if (!type.id.equals("bybit")) return;
      sheet.send("createBybitAccount", NativeApp.data(
          "name", name.getText().toString(),
          "apiKey", key.getText().toString(),
          "apiSecret", secret.getText().toString()));
    });
    sheet.refresh = () -> sheet.canSubmit(NativeApp.flag("bybitReady"));
    sheet.refresh.run();
    sheet.show();
    sheet.focus(name);
  }

  private static void credentialsField(EditText field, boolean secret) {
    field.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
        | (secret ? InputType.TYPE_TEXT_VARIATION_PASSWORD : InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD));
    field.setTypeface(NativeTheme.font(field.getContext(), "Arimo", false));
    field.setImeOptions(field.getImeOptions() | EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
    if (secret) field.setTransformationMethod(PasswordTransformationMethod.getInstance());
  }
}
