package com.vexa.mobile;

import android.content.Context;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.PopupWindow;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;
import java.util.function.IntConsumer;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeForms {
  final NativeApp app;
  final Context c;
  private final List<Sheet> stack = new ArrayList<>();
  private PopupWindow popup;

  NativeForms(NativeApp app) {
    this.app = app;
    c = app.activity;
  }

  void hideKeyboard() {
    View focus = app.activity.getCurrentFocus();
    if (focus != null)
      ((InputMethodManager) c.getSystemService(Context.INPUT_METHOD_SERVICE))
          .hideSoftInputFromWindow(focus.getWindowToken(), 0);
  }

  boolean back() {
    if (popup != null && popup.isShowing()) {
      popup.dismiss();
      return true;
    }
    if (stack.isEmpty()) return false;
    Sheet top = stack.get(stack.size() - 1);
    if (!top.waiting()) top.close();
    return true;
  }

  void closeAll() {
    if (popup != null) popup.dismiss();
    for (Sheet s : new ArrayList<>(stack)) s.dismiss();
  }

  void update() {
    for (Sheet s : stack) {
      s.busy(NativeApp.flag("commandPending") || NativeApp.flag("bybitBusy") || s.request != 0);
      if (s.refresh != null) s.refresh.run();
    }
  }

  void result(JSONObject data) {
    long request = data.optLong("request");
    for (Sheet s : new ArrayList<>(stack)) {
      if (s.request != 0 && s.request == request) {
        s.request = 0;
        if (data.optBoolean("success")) s.dismiss();
        else {
          s.error.setText(data.optString("error"));
          s.error.setVisibility(View.VISIBLE);
          s.busy(false);
        }
        return;
      }
    }
    if (!data.optBoolean("success") && !data.optString("error").isEmpty()) {
      if (!stack.isEmpty()) {
        Sheet s = stack.get(stack.size() - 1);
        s.error.setText(data.optString("error"));
        s.error.setVisibility(View.VISIBLE);
      } else information("Vexa", data.optString("error"));
    }
  }

  final class Sheet {
    final FrameLayout overlay;
    final Panel panel;
    final LinearLayout header, body, footer;
    final TextView error;
    TextView submit, close;
    long request;
    Runnable refresh;
    private boolean allowed = true;
    private final java.util.Map<View, Boolean> enabledState = new java.util.IdentityHashMap<>();

    Sheet(String title, boolean showTitle) {
      hideKeyboard();
      if (popup != null) popup.dismiss();
      overlay = new FrameLayout(c);
      overlay.setBackgroundColor(0x42031528);
      overlay.setClickable(true);
      overlay.setOnClickListener(
          v -> {
            if (!waiting()) close();
          });
      panel = new Panel(c);
      panel.setAlpha(0);
      panel.setBackground(NativeTheme.sheet(c));
      NativeTheme.shadow(panel, 12);
      panel.setPadding(
          NativeTheme.dp(c, NativeTheme.PAGE_INSET),
          NativeTheme.dp(c, 11),
          NativeTheme.dp(c, NativeTheme.PAGE_INSET),
          NativeTheme.dp(c, 23));
      panel.setOnClickListener(v -> {});
      FrameLayout.LayoutParams position =
          new FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
      overlay.addView(panel, position);
      header = NativeTheme.column(c);
      body = NativeTheme.column(c);
      footer = NativeTheme.column(c);
      View handle = new View(c);
      handle.setBackground(NativeTheme.rounded(c, 0x4059616a, 0, 100));
      LinearLayout.LayoutParams handlePosition = NativeTheme.lp(NativeTheme.dp(c, 34), NativeTheme.dp(c, 4));
      handlePosition.gravity = Gravity.CENTER_HORIZONTAL;
      handlePosition.bottomMargin = NativeTheme.dp(c, 13);
      header.addView(handle, handlePosition);
      if (showTitle) {
        LinearLayout row = NativeTheme.row(c);
        row.setMinimumHeight(NativeTheme.dp(c, 54));
        NativeTheme.add(header, row, -2);
        TextView label = NativeTheme.text(c, title, 27, "PTSerif", NativeTheme.INK);
        row.addView(label, new LinearLayout.LayoutParams(0, -2, 1));
        close = NativeTheme.iconButton(c, "M6 6l12 12 M18 6L6 18", "Закрыть", this::close);
        NativeTheme.shadow(close, 0);
        row.addView(close, NativeTheme.lp(NativeTheme.dp(c, 44), NativeTheme.dp(c, 44)));
        NativeTheme.gap(header, 10);
      }
      ScrollView scroll = new ScrollView(c);
      scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);
      scroll.setFillViewport(false);
      scroll.addView(body, new ScrollView.LayoutParams(-1, -2));
      scroll.setClipToPadding(false);
      error = NativeTheme.text(c, "", 13, "Arimo", NativeTheme.EXPENSE);
      error.setVisibility(View.GONE);
      NativeTheme.add(footer, error, -2);
      panel.addView(header, NativeTheme.lp(-1, -2));
      panel.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
      panel.addView(footer, NativeTheme.lp(-1, -2));
      if (stack.isEmpty()) NativeTheme.blurBackground(app.screens.shell, true);
      if (!stack.isEmpty())
        stack
            .get(stack.size() - 1)
            .overlay
            .setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
      androidx.core.view.ViewCompat.setAccessibilityPaneTitle(
          panel, title.isEmpty() ? "Операция" : title);
      app.root.addView(overlay, new FrameLayout.LayoutParams(-1, -1));
      stack.add(this);
      app.screens.shell.setImportantForAccessibility(
          View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
      overlay.setFocusableInTouchMode(true);
      overlay.requestFocus();
    }

    void show() {
      panel.post(
          () -> {
            if (!stack.contains(this)) return;
            panel.setTranslationY(Math.min(panel.getHeight(), NativeTheme.dp(c, 80)));
            panel.setAlpha(0);
            panel.animate().translationY(0).alpha(1).setDuration(180).start();
          });
    }

    void focus(EditText field) {
      panel.post(
          () -> {
            if (stack.contains(this) && field.isShown() && field.isEnabled()) {
              field.requestFocus();
              ((InputMethodManager) c.getSystemService(Context.INPUT_METHOD_SERVICE))
                  .showSoftInput(field, InputMethodManager.SHOW_IMPLICIT);
            }
          });
    }

    boolean waiting() {
      return request != 0 || NativeApp.flag("commandPending") || NativeApp.flag("bybitBusy");
    }

    void close() {
      if (waiting()) return;
      dismiss();
    }

    void dismiss() {
      panel.animate().cancel();
      hideKeyboard();
      app.root.removeView(overlay);
      stack.remove(this);
      if (stack.isEmpty()) {
        NativeTheme.blurBackground(app.screens.shell, false);
        app.screens.shell.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_AUTO);
      } else
        stack
            .get(stack.size() - 1)
            .overlay
            .setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_AUTO);
    }

    void actions(String caption, int color, boolean danger, Runnable action) {
      NativeTheme.gap(footer, 8);
      LinearLayout row = NativeTheme.row(c);
      NativeTheme.add(footer, row, 50);
      if (danger) {
        TextView cancel = NativeTheme.button(c, "Отмена", this::close);
        NativeTheme.outlined(cancel, false, NativeTheme.INK);
        row.addView(cancel, new LinearLayout.LayoutParams(0, -1, 1));
        View gap = new View(c);
        row.addView(gap, NativeTheme.lp(NativeTheme.dp(c, 8), 1));
      }
      submit =
          NativeTheme.button(
              c,
              caption,
              () -> {
                if (!waiting() && allowed) {
                  error.setVisibility(View.GONE);
                  hideKeyboard();
                  action.run();
                }
              });
      NativeTheme.filled(submit, color);
      submit.setGravity(Gravity.CENTER);
      submit.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 15);
      submit.setPadding(NativeTheme.dp(c, 18), 0, NativeTheme.dp(c, 18), 0);
      row.addView(submit, new LinearLayout.LayoutParams(0, -1, 1));
    }

    void send(String name, JSONObject data) {
      if (waiting()) return;
      request = NativeApp.submit(name, data);
      busy(true);
    }

    void canSubmit(boolean value) {
      allowed = value;
      if (submit != null) {
        submit.setEnabled(value && !waiting());
        submit.setAlpha(submit.isEnabled() ? 1 : .55f);
      }
    }

    void busy(boolean value) {
      if (submit != null) {
        submit.setEnabled(!value && allowed);
        submit.setAlpha(submit.isEnabled() ? 1 : .55f);
      }
      if (close != null) close.setEnabled(!value);
      enableTree(body, !value, enabledState);
    }
  }

  private static void enableTree(View view, boolean enabled, java.util.Map<View, Boolean> states) {
    if (!enabled) {
      states.putIfAbsent(view, view.isEnabled());
      view.setEnabled(false);
    } else {
      Boolean old = states.remove(view);
      if (old != null) view.setEnabled(old);
    }
    if (view instanceof ViewGroup)
      for (int i = 0; i < ((ViewGroup) view).getChildCount(); i++)
        enableTree(((ViewGroup) view).getChildAt(i), enabled, states);
  }

  static final class Panel extends LinearLayout {
    Panel(Context c) {
      super(c);
      setOrientation(VERTICAL);
    }

    @Override
    protected void onMeasure(int w, int h) {
      int width = Math.min(MeasureSpec.getSize(w), NativeTheme.dp(getContext(), 480)),
          limit = Math.max(0, MeasureSpec.getSize(h) - NativeTheme.dp(getContext(), 10));
      int inner = Math.max(0, width - getPaddingLeft() - getPaddingRight()),
          desired = getPaddingTop() + getPaddingBottom();
      for (int i = 0; i < getChildCount(); i++) {
        View child = getChildAt(i);
        child.measure(
            MeasureSpec.makeMeasureSpec(inner, MeasureSpec.EXACTLY),
            MeasureSpec.makeMeasureSpec(0, MeasureSpec.UNSPECIFIED));
        desired += child.getMeasuredHeight();
      }
      super.onMeasure(
          MeasureSpec.makeMeasureSpec(width, MeasureSpec.EXACTLY),
          MeasureSpec.makeMeasureSpec(Math.min(limit, desired), MeasureSpec.EXACTLY));
    }
  }

  void information(String title, String text) {
    Sheet s = new Sheet(title, true);
    TextView label = NativeTheme.text(c, text, 16, "Arimo", NativeTheme.MUTED);
    NativeTheme.add(s.body, label, -2);
    NativeTheme.gap(s.body, 10);
    s.show();
  }

  void operationActions(JSONObject row) {
    Sheet s = new Sheet("Операция", true);
    NativeTheme.add(s.body, NativeTheme.text(c, summary(row), 16, "Arimo", NativeTheme.MUTED), -2);
    NativeTheme.gap(s.body, 8);
    TextView edit =
        NativeTheme.button(
            c,
            "Редактировать",
            () -> {
              s.close();
              operation(row);
            });
    NativeTheme.outlined(edit, false, NativeTheme.INK);
    NativeTheme.add(s.body, edit, 48);
    NativeTheme.gap(s.body, 8);
    TextView remove =
        NativeTheme.button(
            c,
            "Удалить",
            () -> {
              s.close();
              remove("removeOperation", row.optString("id"), summary(row));
            });
    NativeTheme.outlined(remove, false, NativeTheme.ACCENT);
    NativeTheme.add(s.body, remove, 48);
    s.show();
  }

  String summary(JSONObject d) {
    return d.optString("accountText")
        + (d.optInt("type") == 2
            ? " " + d.optString("secondaryAccountText")
            : " · " + d.optString("categoryText"))
        + " · "
        + NativeApp.amountText(d.optString("primaryAmountText"));
  }

  void recordMenu(View anchor, JSONObject row, boolean category) {
    menu(
        anchor,
        new String[] {"История", "Редактировать", "Удалить"},
        index -> {
          if (index == 0)
            app.screens.openHistory(
                category ? "" : row.optString("id"), category ? row.optString("id") : "");
          else if (index == 1) {
            if (category) category(row);
            else account(row);
          } else
            remove(
                category ? "removeCategory" : "removeAccount",
                row.optString("id"),
                row.optString("name"));
        },
        true);
  }

  void remove(String command, String id, String description) {
    Sheet s =
        new Sheet(
            command.equals("removeOperation")
                ? "Удалить операцию?"
                : command.equals("removeCategory") ? "Удалить категорию?" : "Удалить счёт?",
            true);
    NativeTheme.add(s.body, NativeTheme.text(c, description, 16), -2);
    NativeTheme.gap(s.body, 20);
    s.actions("Удалить", NativeTheme.ACCENT, true, () -> s.send(command, NativeApp.data("id", id)));
    s.show();
  }

  void menu(View anchor, String[] labels, IntConsumer selected, boolean record) {
    JSONArray rows = new JSONArray();
    String history = "M3 10a9 9 0 1 1 2 8 M3 4v6h6 M12 7v5l3 2";
    String[] paths = record
        ? new String[] {history, "M4 16L16 4l4 4L8 20l-5 1z M13 7l4 4",
            "M4 6h16 M9 6V3h6v3 M6 6l1 15h10l1-15 M10 10v7 M14 10v7"}
        : new String[] {"M12 3v9h9 M9 3.5A9 9 0 1 0 20.5 15", history,
            "M4 6h8 M16 6h4 M4 12h3 M11 12h9 M4 18h8 M16 18h4 M12 3v6 M7 9v6 M16 15v6"};
    for (int i = 0; i < labels.length; i++)
      rows.put(NativeApp.data("id", String.valueOf(i), "name", labels[i],
          "iconPath", i < paths.length ? paths[i] : "", "danger", record && i == 2));
    choices(
        anchor,
        rows,
        "",
        data -> selected.accept(Integer.parseInt(data.optString("id"))),
        record ? 220 : 260);
  }

  void choices(
      View anchor,
      JSONArray source,
      String selected,
      Consumer<JSONObject> picked,
      int requestedWidth) {
    hideKeyboard();
    if (popup != null) popup.dismiss();
    NativeList list = new NativeList(c, false);
    list.setBackground(NativeTheme.rounded(c, NativeTheme.SIDEBAR, 0x99ffffff, 23));
    list.setClipToOutline(true);
    int inset = NativeTheme.dp(c, 8);
    list.setPadding(inset, inset, inset, inset);
    List<NativeList.Row> rows = new ArrayList<>();
    int selectedIndex = 0;
    for (int i = 0; i < source.length(); i++) {
      JSONObject d = source.optJSONObject(i);
      if (d == null) continue;
      boolean on = d.optString("id").equals(selected);
      if (on) selectedIndex = i;
      rows.add(new NativeList.Row(NativeList.CHOICE, d.optString("id"), d, on));
    }
    list.submit(rows);
    int available = app.root.getHeight() - app.root.getPaddingTop() - app.root.getPaddingBottom();
    int width =
        Math.min(
            Math.max(anchor.getWidth(), NativeTheme.dp(c, requestedWidth)),
            app.root.getWidth() - NativeTheme.dp(c, 16));
    popup =
        new PopupWindow(
            list,
            width,
            Math.min(
                NativeTheme.dp(c, 52 * Math.max(1, rows.size()) + 16),
                Math.max(NativeTheme.dp(c, 48), (int) (available * .45))),
            true);
    PopupWindow own = popup;
    own.setBackgroundDrawable(NativeTheme.rounded(c, NativeTheme.SIDEBAR, 0, 23));
    own.setOutsideTouchable(true);
    own.setInputMethodMode(PopupWindow.INPUT_METHOD_NOT_NEEDED);
    own.setElevation(NativeTheme.dp(c, 12));
    list.action =
        (data, v) -> {
          own.dismiss();
          picked.accept(data);
        };
    int[] location = new int[2];
    anchor.getLocationOnScreen(location);
    int[] rootPosition = new int[2];
    app.root.getLocationOnScreen(rootPosition);
    int x =
        Math.max(
            rootPosition[0] + NativeTheme.dp(c, 8),
            Math.min(
                location[0], rootPosition[0] + app.root.getWidth() - width - NativeTheme.dp(c, 8)));
    own.showAsDropDown(anchor, x - location[0], 0, Gravity.LEFT);
    list.scrollToPosition(selectedIndex);
  }

  void currency(View anchor, String value, Consumer<String> selected) {
    JSONArray rows = new JSONArray();
    JSONArray codes = NativeApp.array("currencyCodes");
    for (int i = 0; i < codes.length(); i++) {
      String code = codes.optString(i);
      rows.put(NativeApp.data("id", code, "name", code));
    }
    choices(anchor, rows, value, d -> selected.accept(d.optString("id")), 120);
  }

  final class Choice {
    final TextView field, caption;
    final LinearLayout wrapper;
    final String label;
    JSONArray values;
    String id = "";
    Runnable changed;

    Choice(LinearLayout parent, String label, JSONArray source, String value) {
      this.label = label;
      values = source;
      wrapper = NativeTheme.column(c);
      caption = label(wrapper, label);
      field = NativeTheme.button(c, "", () -> open());
      field.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 16);
      field.setGravity(Gravity.LEFT | Gravity.CENTER_VERTICAL);
      field.setPadding(0, 0, NativeTheme.dp(c, 4), 0);
      NativeTheme.single(field);
      field.setCompoundDrawables(
          null, null, NativeTheme.iconDrawable(c, "M5 9l7 7 7-7", NativeTheme.MUTED, 18), null);
      NativeTheme.add(wrapper, field, 44);
      NativeTheme.line(wrapper, NativeTheme.INK);
      NativeTheme.add(parent, wrapper, -2);
      id = value;
      render();
    }

    void open() {
      choices(
          field,
          values,
          id,
          d -> {
            id = d.optString("id");
            render();
            if (changed != null) changed.run();
          },
          120);
    }

    void source(JSONArray source) {
      values = source;
      if (find(id) == null) id = source.length() > 0 ? source.optJSONObject(0).optString("id") : "";
      render();
    }

    JSONObject find(String value) {
      for (int i = 0; i < values.length(); i++) {
        JSONObject d = values.optJSONObject(i);
        if (d != null && d.optString("id").equals(value)) return d;
      }
      return null;
    }

    void render() {
      JSONObject d = find(id);
      NativeTheme.set(field, (d == null ? "Выберите" : d.optString("name")));
      field.setContentDescription(label + ", " + (d == null ? "Не выбрано" : d.optString("name")));
    }

    void enabled(boolean enabled) {
      field.setEnabled(enabled);
      field.setAlpha(enabled ? 1 : .55f);
    }
  }

  TextView label(LinearLayout parent, String caption) {
    TextView t = NativeTheme.text(c, caption, 14, "Arimo", NativeTheme.MUTED);
    NativeTheme.add(parent, t, -2);
    NativeTheme.gap(parent, 4);
    return t;
  }

  EditText input(
      LinearLayout parent, String label, String value, String hint, boolean numeric, int length) {
    TextView caption = label(parent, label);
    EditText field = NativeTheme.edit(c, label, value, hint, numeric, length);
    field.setTag(caption);
    NativeTheme.add(parent, NativeTheme.underlined(c, field), -2);
    NativeTheme.gap(parent, 8);
    return field;
  }

  static void labelStyle(EditText field, int size, int color) {
    Object tag = field.getTag();
    if (tag instanceof TextView) {
      TextView label = (TextView) tag;
      label.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, size);
      label.setTextColor(color);
    }
  }

  JSONArray options(String... labels) {
    JSONArray result = new JSONArray();
    for (int i = 0; i < labels.length; i++)
      result.put(NativeApp.data("id", String.valueOf(i), "name", labels[i]));
    return result;
  }

  JSONArray currencies() {
    JSONArray result = new JSONArray();
    JSONArray codes = NativeApp.array("currencyCodes");
    for (int i = 0; i < codes.length(); i++)
      result.put(NativeApp.data("id", codes.optString(i), "name", codes.optString(i)));
    return result;
  }

  static String first(JSONArray rows) {
    return rows.length() == 0 ? "" : rows.optJSONObject(0).optString("id");
  }

  void category(JSONObject edit) {
    new NativeCategoryDialog(this, edit);
  }

  void operation(JSONObject edit) {
    new NativeOperationDialog(this, edit);
  }

  TextView dateField(LinearLayout parent, String title, String value, String today) {
    TextView field = NativeTheme.button(c, value, () -> {});
    field.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 16);
    field.setTag(value);
    field.setGravity(Gravity.LEFT | Gravity.CENTER_VERTICAL);
    field.setPadding(0, 0, 0, 0);
    field.setOnClickListener(
        v ->
            new NativeCalendar(
                this,
                title,
                (String) field.getTag(),
                today,
                date -> {
                  field.setTag(date);
                  field.setText(date);
                  field.setContentDescription(title + ", " + date);
                }));
    field.setText(value);
    field.setCompoundDrawables(
        null,
        null,
        NativeTheme.iconDrawable(
            c, "M2 6h16v14H2z M6 4v4 M14 4v4 M2 10h16 M6 14h2 M12 14h2", NativeTheme.INK, 20),
        null);
    field.setContentDescription(title + ", " + value);
    NativeTheme.add(parent, field, 43);
    NativeTheme.line(parent, NativeTheme.INK);
    return field;
  }

  void account(JSONObject edit) {
    if (edit == null ? NativeApp.state().optInt("selectedAsset") == 1 : edit.optInt("type") == 5)
      new NativeCryptoAccountDialog(this, edit);
    else new NativeAccountDialog(this, edit);
  }
}
