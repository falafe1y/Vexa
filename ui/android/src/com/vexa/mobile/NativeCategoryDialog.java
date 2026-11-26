package com.vexa.mobile;

import android.content.Context;
import android.widget.EditText;
import org.json.JSONObject;

final class NativeCategoryDialog {
  NativeCategoryDialog(NativeForms forms, JSONObject edit) {
    final Context c = forms.c;
    NativeForms.Sheet s =
        forms.new Sheet(edit == null ? "Новая категория" : "Редактировать категорию", true);
    EditText name =
        forms.input(
            s.body,
            "Название",
            edit == null ? "" : edit.optString("name"),
            "Например, Продукты",
            false,
            0);
    NativeForms.Choice type =
        forms
        .new Choice(
            s.body,
            "Тип категории",
            forms.options("Доход", "Расход"),
            String.valueOf(edit == null ? 1 : edit.optInt("type")));
    s.actions(
        edit == null ? "Добавить категорию" : "Сохранить",
        NativeTheme.ACCENT,
        false,
        () ->
            s.send(
                edit == null ? "createCategory" : "updateCategory",
                NativeApp.data(
                    "id",
                    edit == null ? "" : edit.optString("id"),
                    "name",
                    name.getText().toString(),
                    "type",
                    Integer.parseInt(type.id))));
    NativeForms.labelStyle(name, 14, NativeTheme.MUTED);
    type.caption.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
    type.caption.setTextColor(NativeTheme.MUTED);
    s.show();
    s.focus(name);
  }
}
