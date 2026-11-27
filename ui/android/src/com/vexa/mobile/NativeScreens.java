package com.vexa.mobile;

import android.content.Context;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.View;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeScreens {
  final NativeApp app;
  final FrameLayout shell;
  private final FrameLayout column;
  private final FrameLayout pages;
  private final Page[] built = new Page[6];
  private final LinearLayout navigation;
  private NativeTheme.Acrylic navigationSurface;
  private final TextView[] tabs = new TextView[5];
  private final NativeTheme.Icon[] icons = new NativeTheme.Icon[5];
  private int selected;
  private boolean pendingInvestmentAccount;
  private String navState = "";

  NativeScreens(NativeApp app) {
    this.app = app;
    Context c = app.activity;
    shell =
        new FrameLayout(c) {
          @Override
          protected void onMeasure(int w, int h) {
            int width = MeasureSpec.getSize(w), height = MeasureSpec.getSize(h);
            int max = NativeTheme.dp(c, 480);
            column.measure(
                MeasureSpec.makeMeasureSpec(Math.min(width, max), MeasureSpec.EXACTLY),
                MeasureSpec.makeMeasureSpec(height, MeasureSpec.EXACTLY));
            setMeasuredDimension(width, height);
          }

          @Override
          protected void onLayout(boolean changed, int l, int t, int r, int b) {
            int left = (getWidth() - column.getMeasuredWidth()) / 2;
            column.layout(left, 0, left + column.getMeasuredWidth(), getHeight());
          }
        };
    column = new FrameLayout(c);
    column.setClipChildren(false);
    shell.addView(column, new FrameLayout.LayoutParams(-1, -1));
    pages = new FrameLayout(c) {
      @Override
      public void onDescendantInvalidated(View child, View target) {
        super.onDescendantInvalidated(child, target);
        if (navigationSurface != null) navigationSurface.invalidate();
      }
    };
    column.addView(pages, new FrameLayout.LayoutParams(-1, -1));
    View fade = new View(c);
    fade.setBackground(new android.graphics.drawable.GradientDrawable(
        android.graphics.drawable.GradientDrawable.Orientation.BOTTOM_TOP,
        new int[] {NativeTheme.PAPER, 0x99f3eddf, 0x00f3eddf}));
    column.addView(fade, new FrameLayout.LayoutParams(
        -1, NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE), Gravity.BOTTOM));
    navigation = NativeTheme.row(c);
    navigation.setPadding(NativeTheme.dp(c, 8), NativeTheme.dp(c, 6),
        NativeTheme.dp(c, 8), NativeTheme.dp(c, 6));
    navigationSurface = new NativeTheme.Acrylic(c, pages);
    navigationSurface.addView(navigation, new FrameLayout.LayoutParams(-1, -1));
    FrameLayout.LayoutParams navPosition = new FrameLayout.LayoutParams(
        -1, NativeTheme.dp(c, 74), Gravity.BOTTOM);
    navPosition.setMargins(NativeTheme.dp(c, 16), 0, NativeTheme.dp(c, 16), NativeTheme.dp(c, 15));
    column.addView(navigationSurface, navPosition);
    String[] labels = {"Обзор", "Категории", "+", "Счета", "Ещё"};
    String[] paths = {
      "M3 4h8v7H3z M14 4h7v7h-7z M3 14h8v6H3z M14 14h7v6h-7z",
      "M3 7v12h18V7h-9l-2-2H3z M3 10h18",
      "",
      "M3 6h18v13H3z M3 10h18 M6 15h5",
      "M5 12h.01 M12 12h.01 M19 12h.01"
    };
    for (int i = 0; i < 5; i++) {
      final int index = i;
      LinearLayout cell =
          new LinearLayout(c) {
            private final android.graphics.Paint paint = new android.graphics.Paint();

            @Override
            protected void dispatchDraw(android.graphics.Canvas canvas) {
              super.dispatchDraw(canvas);
              if (index == 4 && NativeApp.flag("updateAvailable")) {
                paint.setColor(NativeTheme.ACCENT);
                canvas.drawCircle(
                    getWidth() - NativeTheme.dp(c, 9),
                    NativeTheme.dp(c, 9),
                    NativeTheme.dp(c, 3),
                    paint);
              }
            }
          };
      cell.setOrientation(LinearLayout.VERTICAL);
      cell.setGravity(Gravity.CENTER);
      navigation.addView(cell, new LinearLayout.LayoutParams(0, -1, i == 2 ? .95f : 1));
      if (i != 2) {
        icons[i] = new NativeTheme.Icon(c, paths[i], NativeTheme.MUTED);
        cell.addView(icons[i], NativeTheme.lp(NativeTheme.dp(c, 21), NativeTheme.dp(c, 21)));
        NativeTheme.gap(cell, 5);
      }
      tabs[i] = NativeTheme.text(c, labels[i], i == 2 ? 30 : 11);
      tabs[i].setGravity(Gravity.CENTER);
      if (i == 2) {
        cell.addView(tabs[i], NativeTheme.lp(NativeTheme.dp(c, 49), NativeTheme.dp(c, 49)));
        NativeTheme.shadow(tabs[i], 4);
      } else NativeTheme.add(cell, tabs[i], -2);
      cell.setFocusable(true);
      cell.setContentDescription(labels[i]);
      cell.setOnClickListener(
          v -> {
            if (index == 4) more(cell);
            else if (index == 2) add();
            else {
              show(index == 3 ? 2 : index);
              if (index == 0) NativeApp.send("resetHistory");
            }
          });
    }
    show(0);
  }

  int page() {
    return selected;
  }

  void show(int index) {
    if (app.forms != null) app.forms.hideKeyboard();
    selected = index;
    if (index != 0) pendingInvestmentAccount = false;
    if (built[index] == null) {
      built[index] = new Page(index);
      pages.addView(built[index].view, new FrameLayout.LayoutParams(-1, -1));
    }
    for (int i = 0; i < built.length; i++)
      if (built[i] != null) built[i].view.setVisibility(i == index ? View.VISIBLE : View.GONE);
    built[index].update(NativeApp.state());
    updateNavigation();
    app.activity
        .getWindow()
        .getDecorView()
        .post(
            () -> {
              if (built[selected].history != null) built[selected].history.checkEnd();
            });
  }

  void update(JSONObject changes) {
    for (Page p : built) if (p != null) p.update(changes);
    updateNavigation();
    openInvestmentAccountIfNeeded();
  }

  void selectAsset(int tab, boolean fromDashboard) {
    pendingInvestmentAccount = false;
    if (tab == 1) {
      app.forms.information("Криптовалюта", "В разработке");
      return;
    }
    int asset = tab == 0 ? 0 : 1;
    pendingInvestmentAccount = fromDashboard && asset == 1;
    NativeApp.send("asset", "value", asset);
    if (fromDashboard) show(0);
    openInvestmentAccountIfNeeded();
  }

  private void openInvestmentAccountIfNeeded() {
    if (!pendingInvestmentAccount
        || selected != 0
        || !NativeApp.flag("ready")
        || NativeApp.flag("commandPending")
        || NativeApp.state().optInt("selectedAsset") != 1) return;
    pendingInvestmentAccount = false;
    if (NativeApp.array("visibleAccountsModel").length() == 0)
      app.forms.account(null);
  }

  void updateNavigation() {
    int active = selected == 5 ? 0 : selected >= 3 ? 4 : selected == 2 ? 3 : selected;
    boolean add =
        (selected == 0 || selected == 5)
            ? NativeApp.flag("canAddOperation")
            : (selected == 1 || selected == 2)
                && NativeApp.flag("ready")
                && !NativeApp.flag("commandPending");
    String key = active + ":" + add + ":" + NativeApp.flag("updateAvailable");
    if (key.equals(navState)) return;
    navState = key;
    for (int i = 0; i < 5; i++) {
      View cell = navigation.getChildAt(i);
      boolean on = i == active;
      cell.setSelected(on);
      cell.setBackground(NativeTheme.roundedBackground(
          app.activity, on && i != 2 ? 0x99e9e0ce : 0, NativeTheme.SOFT, 0, 20));
      if (i == 2) {
        tabs[i].setText("");
        tabs[i].setPadding(NativeTheme.dp(app.activity, 12), 0, NativeTheme.dp(app.activity, 12), 0);
        tabs[i].setCompoundDrawables(NativeTheme.iconDrawable(app.activity,
            "M12 5v14 M5 12h14", add ? NativeTheme.SIDEBAR : NativeTheme.MUTED, 24), null, null, null);
        tabs[i].setBackground(NativeTheme.roundedBackground(
            app.activity, add ? NativeTheme.INK : NativeTheme.SOFT, NativeTheme.MUTED, 0, 100));
        tabs[i].setAlpha(add ? 1 : .55f);
        cell.setContentDescription(selected == 1 ? "Добавить категорию"
            : selected == 2 ? "Добавить счёт" : "Добавить операцию");
      }
      tabs[i].setTypeface(NativeTheme.font(app.activity, "Arimo", i != 2 && on));
      tabs[i].setTextColor(
          i == 2
              ? add ? NativeTheme.SIDEBAR : NativeTheme.MUTED
              : on ? NativeTheme.INK : NativeTheme.MUTED);
      if (icons[i] != null) icons[i].color(on ? NativeTheme.INK : NativeTheme.MUTED);
      if (i == 2) cell.setEnabled(add);
    }
    navigation
        .getChildAt(4)
        .setContentDescription(
            NativeApp.flag("updateAvailable") ? "Ещё, доступно обновление" : "Ещё");
  }

  void more(View anchor) {
    app.forms.menu(
        anchor,
        new String[] {"Аналитика", "История операций", "Настройки"},
        choice -> {
          if (choice == 1) {
            show(5);
            NativeApp.send("history", "accountId", "", "categoryId", "");
          } else show(choice == 0 ? 3 : 4);
        },
        false);
  }

  void add() {
    if (selected == 1) app.forms.category(null);
    else if (selected == 2) app.forms.account(null);
    else app.forms.operation(null);
  }

  void openHistory(String account, String category) {
    show(5);
    NativeApp.send("history", "accountId", account, "categoryId", category);
  }

  private boolean has(JSONObject changes, String... keys) {
    for (String k : keys) if (changes.has(k)) return true;
    return false;
  }

  final class Page {
    final int index;
    final LinearLayout view;
    NativeList history, strip, accounts, income, expense, legend;
    TextView total,
        amountsToggle,
        title,
        categoryCaption,
        summary,
        summaryCaption,
        updateButton,
        version,
        baseCurrency,
        keyRate,
        keyRateCaption,
        inflation,
        inflationCaption,
        expenseCount,
        incomeCount,
        noAccounts;
    final boolean compact = app.activity.getResources().getConfiguration().screenHeightDp < 584;
    EditText search;
    LinearLayout searchRow;
    TextView[] assetTabs, filterTabs;
    NativeChart chart;
    long endRevision = -1, filterRevision = -1;
    int endCount = -1;
    final java.util.IdentityHashMap<JSONObject, NativeList.Row> historyRows =
        new java.util.IdentityHashMap<>();

    Page(int index) {
      this.index = index;
      Context c = app.activity;
      view = NativeTheme.column(c);
      if (index == 0 || index == 5) historyPage(c);
      else if (index == 1) categories(c);
      else if (index == 2) accounts(c);
      else if (index == 3) analytics(c);
      else settings(c);
    }

    void historyPage(Context c) {
      if (index == 0) {
        LinearLayout top = NativeTheme.column(c);
        top.setPadding(
            NativeTheme.dp(c, NativeTheme.PAGE_INSET), NativeTheme.dp(c, compact ? 8 : 24), NativeTheme.dp(c, NativeTheme.PAGE_INSET), 0);
        NativeTheme.add(view, top, -2);
        TextView caption = NativeTheme.text(c, "ОБЩИЙ ОСТАТОК", 12, "Cousine", NativeTheme.MUTED);
        caption.setLetterSpacing(.1f);
        NativeTheme.add(top, caption, -2);
        NativeTheme.gap(top, compact ? 4 : 7);
        total = NativeTheme.text(c, "—", compact ? 32 : 44, "PTSerif", NativeTheme.INK);
        NativeTheme.single(total);
        total.setLetterSpacing(-1.2f / (compact ? 32 : 44));
        androidx.core.widget.TextViewCompat.setAutoSizeTextTypeUniformWithConfiguration(
            total, 17, compact ? 32 : 44, 1, android.util.TypedValue.COMPLEX_UNIT_DIP);
        LinearLayout totalRow = NativeTheme.row(c);
        totalRow.addView(total, new LinearLayout.LayoutParams(0, -1, 1));
        amountsToggle = NativeTheme.button(c, "", NativeApp::toggleAmounts);
        NativeTheme.round(amountsToggle, true);
        totalRow.addView(
            amountsToggle, NativeTheme.lp(NativeTheme.dp(c, 44), NativeTheme.dp(c, 44)));
        NativeTheme.add(top, totalRow, compact ? 44 : 56);
        NativeTheme.gap(top, compact ? 10 : 17);
        assetSelector(c, top, true);
        NativeTheme.line(top, NativeTheme.LINE);
        NativeTheme.gap(top, compact ? 8 : 18);
        LinearLayout accountTitle = NativeTheme.row(c);
        NativeTheme.add(top, accountTitle, 26);
        accountTitle.addView(
            NativeTheme.text(c, "Счета", 24, "PTSerif", NativeTheme.INK),
            new LinearLayout.LayoutParams(0, -1, 1));
        TextView all =
            NativeTheme.button(c, "Вся история", () -> NativeApp.send("account", "id", ""));
        all.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 14);
        all.setTextColor(NativeTheme.MUTED);
        accountTitle.addView(all, NativeTheme.lp(-2, -1));
        NativeTheme.gap(top, 10);
      } else {
        LinearLayout head = NativeTheme.column(c);
        NativeTheme.horizontalPadding(head, NativeTheme.PAGE_INSET);
        NativeTheme.add(view, head, -2);
        NativeTheme.gap(head, compact ? 8 : 20);
        backRow(head, () -> {
          show(0);
          NativeApp.send("resetHistory");
        });
        title = heading(head, "История операций");
        NativeTheme.gap(head, 16);
      }
      if (index == 5) NativeTheme.gap(view, 8);
      strip = new NativeList(c, true);
      strip.compact = compact;
      strip.setPadding(NativeTheme.dp(c, NativeTheme.PAGE_INSET), NativeTheme.dp(c, 4),
          NativeTheme.dp(c, NativeTheme.PAGE_INSET), NativeTheme.dp(c, 10));
      strip.setClipChildren(false);
      NativeTheme.add(view, strip, compact ? 115 : 134);
      if (index == 5) NativeTheme.gap(view, 12);
      if (index == 0) {
        noAccounts = NativeTheme.text(c, "Счетов пока нет", 14, "Arimo", NativeTheme.MUTED);
        NativeTheme.horizontalPadding(noAccounts, NativeTheme.PAGE_INSET);
        NativeTheme.add(view, noAccounts, 35);
        noAccounts.setVisibility(View.GONE);
      }
      strip.action = (d, a) -> NativeApp.send("account", "id", d.optString("id"));
      if (index == 0) {
        LinearLayout heading = NativeTheme.row(c);
        NativeTheme.horizontalPadding(heading, NativeTheme.PAGE_INSET);
        NativeTheme.add(view, heading, 50);
        heading.addView(
            NativeTheme.text(c, "История", 23, "PTSerif", NativeTheme.INK),
            new LinearLayout.LayoutParams(0, -1, 1));
        TextView toggle =
            NativeTheme.button(
                c,
                "",
                () -> {
                  searchRow.setVisibility(
                      searchRow.getVisibility() == View.GONE ? View.VISIBLE : View.GONE);
                  if (searchRow.getVisibility() == View.VISIBLE) {
                    search.requestFocus();
                    ((android.view.inputmethod.InputMethodManager)
                            c.getSystemService(Context.INPUT_METHOD_SERVICE))
                        .showSoftInput(search, 0);
                  } else NativeApp.send("search", "text", "");
                });
        NativeTheme.round(toggle, true);
        toggle.setCompoundDrawables(
            NativeTheme.iconDrawable(
                c, "M19 19l-5-5 M16 9a7 7 0 1 1-14 0a7 7 0 1 1 14 0", NativeTheme.INK, 20),
            null,
            null,
            null);
        toggle.setContentDescription("Поиск операций");
        toggle.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 28);
        heading.addView(toggle, NativeTheme.lp(NativeTheme.dp(c, 44), NativeTheme.dp(c, 44)));
      }
      searchRow = NativeTheme.row(c);
      NativeTheme.horizontalPadding(searchRow, NativeTheme.PAGE_INSET);
      NativeTheme.add(view, searchRow, 52);
      if (index == 0) searchRow.setVisibility(View.GONE);
      search =
          NativeTheme.edit(
              c,
              "Поиск операций",
              NativeApp.string("historySearchText"),
              "Категория, описание или сумма",
              false,
              0);
      searchRow.addView(NativeTheme.underlined(c, search), new LinearLayout.LayoutParams(0, -1, 1));
      search.addTextChangedListener(
          new TextWatcher() {
            public void beforeTextChanged(CharSequence s, int start, int count, int after) {}

            public void onTextChanged(CharSequence s, int start, int before, int count) {
              if (!s.toString().equals(NativeApp.string("historySearchText")))
                NativeApp.send("search", "text", s.toString());
            }

            public void afterTextChanged(Editable e) {}
          });
      TextView clear =
          NativeTheme.button(
              c,
              "×",
              () -> {
                search.setText("");
                NativeApp.send("search", "text", "");
              });
      clear.setContentDescription("Очистить поиск");
      searchRow.addView(clear, NativeTheme.lp(NativeTheme.dp(c, 36), -1));
      if (index == 5) {
        LinearLayout filters = NativeTheme.row(c);
        NativeTheme.horizontalPadding(filters, NativeTheme.PAGE_INSET);
        NativeTheme.add(view, filters, 44);
        filterTabs = new TextView[4];
        String[] labels = {"Все", "Расходы", "Доходы", "Переводы"};
        int[] types = {-1, 1, 0, 2};
        for (int i = 0; i < 4; i++) {
          final int type = types[i];
          filterTabs[i] =
              NativeTheme.button(c, labels[i], () -> NativeApp.send("type", "value", type));
          filterTabs[i].setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 13);
          filters.addView(filterTabs[i], new LinearLayout.LayoutParams(0, -1, 1));
        }
      }
      history = new NativeList(c, false);
      history.setPadding(NativeTheme.dp(c, NativeTheme.PAGE_INSET), 0,
          NativeTheme.dp(c, NativeTheme.PAGE_INSET), NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE));
      view.addView(history, new LinearLayout.LayoutParams(-1, 0, 1));
      history.action = (d, a) -> app.forms.operationActions(d);
      history.nearEnd =
          () -> {
            int count = NativeApp.array("historyModel").length();
            long revision = NativeApp.state().optLong("historyRevision");
            if (selected != index
                || count == 0
                || NativeApp.flag("historyLoading")
                || !NativeApp.flag("historyHasMore")
                || !NativeApp.string("historyCaption").isEmpty()) return;
            if (endCount == count && endRevision == revision) return;
            endCount = count;
            endRevision = revision;
            NativeApp.send("more", "count", count, "revision", revision);
          };
    }

    void assetSelector(Context c, LinearLayout parent, boolean fromDashboard) {
      LinearLayout assets = NativeTheme.row(c);
      NativeTheme.add(parent, assets, 45);
      assetTabs = new TextView[3];
      String[] names = {"Фиат", "Криптовалюта", "Инвестиции"};
      for (int i = 0; i < names.length; i++) {
        final int tabIndex = i;
        assetTabs[i] =
            NativeTheme.button(
                c, names[i], () -> selectAsset(tabIndex, fromDashboard));
        NativeTheme.tab(assetTabs[i]);
        assetTabs[i].setPadding(0, 0, 0, NativeTheme.dp(c, 10));
        LinearLayout.LayoutParams tab = new LinearLayout.LayoutParams(-2, -1);
        if (i > 0) tab.leftMargin = NativeTheme.dp(c, 20);
        assets.addView(assetTabs[i], tab);
      }
      assets.addView(new View(c), new LinearLayout.LayoutParams(0, 1, 1));
    }

    void accounts(Context c) {
      title = heading(view, "Счета / " + NativeApp.string("selectedAssetName"), true);
      LinearLayout selector = NativeTheme.column(c);
      NativeTheme.horizontalPadding(selector, NativeTheme.PAGE_INSET);
      NativeTheme.gap(selector, 8);
      assetSelector(c, selector, false);
      NativeTheme.line(selector, NativeTheme.LINE);
      NativeTheme.add(view, selector, -2);
      accounts = new NativeList(c, false);
      accounts.setPadding(NativeTheme.dp(c, NativeTheme.PAGE_INSET), 0,
          NativeTheme.dp(c, NativeTheme.PAGE_INSET), NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE));
      view.addView(accounts, new LinearLayout.LayoutParams(-1, 0, 1));
      accounts.action = (d, a) -> app.forms.recordMenu(a, d, false);
    }

    void categories(Context c) {
      heading(view, "Категории", true);
      LinearLayout body = NativeTheme.row(c);
      body.setGravity(Gravity.TOP);
      NativeTheme.horizontalPadding(body, NativeTheme.PAGE_INSET);
      view.addView(body, new LinearLayout.LayoutParams(-1, 0, 1));
      LinearLayout left = NativeTheme.column(c), right = NativeTheme.column(c);
      body.addView(left, new LinearLayout.LayoutParams(0, -1, 1));
      View gap = new View(c);
      body.addView(gap, NativeTheme.lp(NativeTheme.dp(c, 18), 1));
      body.addView(right, new LinearLayout.LayoutParams(0, -1, 1));
      expenseCount = categoryHeading(left, "Расходы", NativeTheme.EXPENSE);
      incomeCount = categoryHeading(right, "Доходы", NativeTheme.GREEN);
      expense = new NativeList(c, false);
      income = new NativeList(c, false);
      left.addView(expense, new LinearLayout.LayoutParams(-1, 0, 1));
      right.addView(income, new LinearLayout.LayoutParams(-1, 0, 1));
      expense.setPadding(0, 0, 0, NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE));
      income.setPadding(0, 0, 0, NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE));
      expense.action = income.action = (d, a) -> app.forms.recordMenu(a, d, true);
    }

    TextView categoryHeading(LinearLayout parent, String label, int color) {
      Context c = app.activity;
      NativeTheme.gap(parent, 19);
      LinearLayout row = NativeTheme.row(c);
      NativeTheme.add(parent, row, 26);
      row.addView(
          NativeTheme.text(c, label, 13, "Cousine", color),
          new LinearLayout.LayoutParams(0, -1, 1));
      TextView count = NativeTheme.text(c, "0", 11, "Cousine", NativeTheme.MUTED);
      row.addView(count, NativeTheme.lp(-2, -1));
      NativeTheme.line(parent, NativeTheme.LINE);
      return count;
    }

    LinearLayout scrolling(Context c, String name) {
      ScrollView scroll = new ScrollView(c);
      scroll.setFillViewport(false);
      scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);
      NativeTheme.add(view, scroll, -1);
      LinearLayout content = NativeTheme.column(c);
      content.setPadding(
          NativeTheme.dp(c, NativeTheme.PAGE_INSET),
          NativeTheme.dp(c, 20),
          NativeTheme.dp(c, NativeTheme.PAGE_INSET),
          NativeTheme.dp(c, NativeTheme.NAVIGATION_SPACE));
      scroll.addView(content, new ScrollView.LayoutParams(-1, -2));
      backRow(content, () -> {
        show(0);
        NativeApp.send("resetHistory");
      });
      NativeTheme.gap(content, 16);
      heading(content, name);
      return content;
    }

    void analytics(Context c) {
      LinearLayout body = scrolling(c, "Аналитика");
      NativeTheme.gap(body, 16);
      NativeTheme.add(
          body, NativeTheme.text(c, "Расходы по категориям", 23, "PTSerif", NativeTheme.INK), -2);
      NativeTheme.gap(body, 14);
      NativeTheme.add(
          body, NativeTheme.text(c, "За всё время", 14, "Arimo", NativeTheme.MUTED), -2);
      NativeTheme.gap(body, 14);
      summary = NativeTheme.text(c, "", 27, "PTSerif", NativeTheme.INK);
      NativeTheme.add(body, summary, -2);
      summaryCaption = NativeTheme.text(c, "", 14, "Arimo", NativeTheme.MUTED);
      NativeTheme.add(body, summaryCaption, -2);
      NativeTheme.gap(body, 14);
      chart = new NativeChart(c);
      LinearLayout.LayoutParams cp = NativeTheme.lp(-1, NativeTheme.dp(c, 278));
      cp.gravity = Gravity.CENTER_HORIZONTAL;
      body.addView(chart, cp);
      NativeTheme.gap(body, 22);
      legend = new NativeList(c, false);
      legend.setNestedScrollingEnabled(false);
      NativeTheme.add(body, legend, -2);
    }

    void settings(Context c) {
      LinearLayout body = scrolling(c, "Настройки");
      NativeTheme.gap(body, 16);
      NativeTheme.add(
          body, NativeTheme.text(c, "БАЗОВАЯ ВАЛЮТА", 12, "Cousine", NativeTheme.MUTED), -2);
      NativeTheme.gap(body, 8);
      baseCurrency =
          NativeTheme.button(
              c,
              "",
              () ->
                  app.forms.currency(
                      baseCurrency,
                      NativeApp.string("baseCurrencyCode"),
                      value -> NativeApp.send("baseCurrency", "currency", value)));
      baseCurrency.setTextSize(android.util.TypedValue.COMPLEX_UNIT_DIP, 25);
      baseCurrency.setTypeface(NativeTheme.font(c, "PTSerif", false));
      baseCurrency.setGravity(Gravity.LEFT | Gravity.CENTER_VERTICAL);
      baseCurrency.setPadding(0, 0, 0, 0);
      baseCurrency.setCompoundDrawables(null, null,
          NativeTheme.iconDrawable(c, "M8 5l7 7-7 7", NativeTheme.MUTED, 19), null);
      NativeTheme.add(body, baseCurrency, 56);
      NativeTheme.gap(body, 16);
      NativeTheme.line(body, NativeTheme.LINE);
      NativeTheme.gap(body, 20);
      NativeTheme.add(body,
          NativeTheme.text(c, "ДАННЫЕ БАНКА РОССИИ", 12, "Cousine", NativeTheme.MUTED), -2);
      NativeTheme.gap(body, 16);
      NativeTheme.add(body,
          NativeTheme.text(c, "Ключевая ставка", 16, "Arimo", NativeTheme.INK), -2);
      NativeTheme.gap(body, 8);
      keyRate = NativeTheme.text(c, "Нет данных", 28, "PTSerif", NativeTheme.INK);
      NativeTheme.add(body, keyRate, -2);
      NativeTheme.gap(body, 8);
      keyRateCaption = NativeTheme.text(c, "", 12, "Arimo", NativeTheme.MUTED);
      NativeTheme.add(body, keyRateCaption, -2);
      NativeTheme.gap(body, 16);
      NativeTheme.line(body, NativeTheme.LINE);
      NativeTheme.gap(body, 16);
      NativeTheme.add(body,
          NativeTheme.text(c, "Годовая инфляция", 16, "Arimo", NativeTheme.INK), -2);
      NativeTheme.gap(body, 8);
      inflation = NativeTheme.text(c, "Нет данных", 28, "PTSerif", NativeTheme.INK);
      NativeTheme.add(body, inflation, -2);
      NativeTheme.gap(body, 8);
      inflationCaption = NativeTheme.text(c, "", 12, "Arimo", NativeTheme.MUTED);
      NativeTheme.add(body, inflationCaption, -2);
      NativeTheme.gap(body, 16);
      NativeTheme.add(body,
          NativeTheme.text(c, "Источники: Банк России, Росстат. Проверка обновлений — раз в день.",
              12, "Arimo", NativeTheme.MUTED), -2);
      NativeTheme.gap(body, 16);
      NativeTheme.line(body, NativeTheme.LINE);
      NativeTheme.gap(body, 16);
      version = NativeTheme.text(c, "", 12, "Cousine", NativeTheme.MUTED);
      NativeTheme.add(body, version, -2);
      NativeTheme.gap(body, 16);
      updateButton = NativeTheme.button(c, "ПОЛУЧИТЬ ОБНОВЛЕНИЕ", () -> NativeApp.send("release"));
      NativeTheme.outlined(updateButton, false, NativeTheme.INK);
      NativeTheme.add(body, updateButton, 48);
    }

    void update(JSONObject changes) {
      if (total != null)
        NativeTheme.set(total, NativeApp.amountText(NativeApp.string("totalBalanceText")));
      if (amountsToggle != null
          && (changes.has("amountsHidden")
              || amountsToggle.getCompoundDrawables()[0] == null)) {
        boolean hidden = NativeApp.amountsHidden();
        String path = "M2 12Q12 2 22 12Q12 22 2 12Z M15 12A3 3 0 1 1 9 12A3 3 0 1 1 15 12";
        if (hidden) path += " M3 3L21 21";
        amountsToggle.setCompoundDrawables(
            NativeTheme.iconDrawable(app.activity, path, NativeTheme.INK, 20),
            null, null, null);
        amountsToggle.setSelected(hidden);
        amountsToggle.setContentDescription(hidden ? "Показать суммы" : "Скрыть суммы");
      }
      if (changes.has("amountsHidden")) {
        for (NativeList list : new NativeList[] {history, strip, accounts, legend})
          if (list != null) list.refreshAmounts();
      }
      if (assetTabs != null)
        for (int i = 0; i < 3; i++) {
          boolean on = i != 1 && (i == 0 ? 0 : 1) == NativeApp.state().optInt("selectedAsset");
          assetTabs[i].setTextColor(on ? NativeTheme.INK : NativeTheme.MUTED);
          assetTabs[i].setTypeface(NativeTheme.font(app.activity, "Arimo", on));
          assetTabs[i].setSelected(on);
          assetTabs[i].setEnabled(
              NativeApp.flag("ready") && !NativeApp.flag("commandPending"));
        }
      if (title != null)
        NativeTheme.set(
            title,
            index == 2
                ? accountHeading()
                : NativeApp.string("historyCategoryName").isEmpty()
                    ? "История операций"
                    : NativeApp.string("historyCategoryName"));
      if (strip != null
          && has(changes, "visibleAccountsModel", "historyAccountId", "selectedAssetBalanceText")) {
        List<NativeList.Row> rows = new ArrayList<>();
        String selectedId = NativeApp.string("historyAccountId");
        if (index == 5) {
          JSONObject all =
              NativeApp.data(
                  "id",
                  "",
                  "name",
                  "Все счета",
                  "primaryText",
                  NativeApp.string("selectedAssetBalanceText"),
                  "typeText",
                  "Общий остаток");
          rows.add(new NativeList.Row(NativeList.CHIP, "all", all, selectedId.isEmpty()));
        }
        JSONArray data = NativeApp.array("visibleAccountsModel");
        for (int i = 0; i < data.length(); i++) {
          JSONObject d = data.optJSONObject(i);
          rows.add(
              new NativeList.Row(
                  NativeList.CHIP, d.optString("id"), d, selectedId.equals(d.optString("id"))));
        }
        strip.submit(rows);
        strip.setVisibility(rows.isEmpty() ? View.GONE : View.VISIBLE);
        if (noAccounts != null)
          noAccounts.setVisibility(
              rows.isEmpty() && NativeApp.flag("ready") ? View.VISIBLE : View.GONE);
      }
      if (filterTabs != null) {
        int[] types = {-1, 1, 0, 2};
        for (int i = 0; i < 4; i++)
          NativeTheme.filter(
              filterTabs[i], NativeApp.state().optInt("historyOperationType", -1) == types[i]);
      }
      if (search != null
          && changes.has("historySearchText")
          && (!search.isShown() || !search.hasFocus())
          && !search.getText().toString().equals(NativeApp.string("historySearchText")))
        search.setText(NativeApp.string("historySearchText"));
      if (history != null) {
        long revision = NativeApp.state().optLong("historyRevision");
        if (has(changes, "historyModel", "historyDays", "historyCaption", "historyRevision")) {
          JSONArray source = NativeApp.array("historyModel");
          JSONObject days = NativeApp.object("historyDays");
          List<NativeList.Row> rows = new ArrayList<>();
          java.util.IdentityHashMap<JSONObject, NativeList.Row> nextRows =
              new java.util.IdentityHashMap<>();
          String last = "";
          for (int i = 0; i < source.length(); i++) {
            JSONObject d = source.optJSONObject(i);
            String date = d.optString("dateText");
            if (!date.equals(last)) {
              JSONObject day = days.optJSONObject(date);
              if (day != null) rows.add(new NativeList.Row(NativeList.DAY, date, day, false));
              last = date;
            }
            NativeList.Row row = historyRows.get(d);
            if (row == null)
              row =
                  new NativeList.Row(
                      NativeList.HISTORY, d.optString("rowId", d.optString("id")), d, false);
            nextRows.put(d, row);
            rows.add(row);
          }
          historyRows.clear();
          historyRows.putAll(nextRows);
          String status = NativeApp.string("historyCaption");
          if (!status.isEmpty())
            rows.add(
                new NativeList.Row(
                    NativeList.STATUS, "status", NativeApp.data("text", status), false));
          if (filterRevision != revision) {
            filterRevision = revision;
            history.scrollToPosition(0);
          }
          history.submit(rows);
        }
        history.enabled(!NativeApp.flag("commandPending") && !NativeApp.flag("historyLoading"));
        history.post(history::checkEnd);
      }
      if (accounts != null && changes.has("visibleAccountsModel")) {
        List<NativeList.Row> rows =
            NativeList.items(NativeApp.array("visibleAccountsModel"), NativeList.ACCOUNT);
        if (rows.isEmpty())
          rows.add(
              new NativeList.Row(
                  NativeList.STATUS, "empty", NativeApp.data("text", "Счетов пока нет"), false));
        accounts.submit(rows);
      }
      if (expense != null && has(changes, "expenseCategoriesModel", "incomeCategoriesModel")) {
        expense.submit(categoryRows("expenseCategoriesModel"));
        income.submit(categoryRows("incomeCategoriesModel"));
        NativeTheme.set(
            expenseCount, String.valueOf(NativeApp.array("expenseCategoriesModel").length()));
        NativeTheme.set(
            incomeCount, String.valueOf(NativeApp.array("incomeCategoriesModel").length()));
      }
      if (legend != null
          && has(changes, "expenseSummaryModel", "expenseTotalText", "expenseSummaryCaption",
              "amountsHidden")) {
        JSONArray data = NativeApp.array("expenseSummaryModel");
        chart.set(data);
        chart.setVisibility(data.length() > 0 ? View.VISIBLE : View.GONE);
        NativeTheme.set(
            summary, "Всего " + NativeApp.amountText(NativeApp.string("expenseTotalText")));
        summary.setVisibility(data.length() > 0 ? View.VISIBLE : View.GONE);
        NativeTheme.set(summaryCaption, NativeApp.string("expenseSummaryCaption"));
        summaryCaption.setVisibility(data.length() == 0 ? View.VISIBLE : View.GONE);
        List<NativeList.Row> rows = new ArrayList<>();
        for (int i = 0; i < data.length(); i++) {
          JSONObject d = NativeApp.parse(data.optJSONObject(i).toString());
          NativeApp.put(d, "color", NativeChart.color(d, i));
          rows.add(
              new NativeList.Row(
                  NativeList.LEGEND, d.optString("id", String.valueOf(i)), d, false));
        }
        legend.submit(rows);
      }
      if (baseCurrency != null) {
        NativeTheme.set(keyRate, NativeApp.string("keyRateText"));
        NativeTheme.set(keyRateCaption, NativeApp.string("keyRateCaption"));
        NativeTheme.set(inflation, NativeApp.string("inflationText"));
        NativeTheme.set(inflationCaption, NativeApp.string("inflationCaption"));
        NativeTheme.set(baseCurrency, NativeApp.string("baseCurrencyCode"));
        NativeTheme.set(version, "Версия Vexa " + NativeApp.string("currentVersion"));
        updateButton.setVisibility(NativeApp.flag("updateAvailable") ? View.VISIBLE : View.GONE);
      }
      if (accounts != null) accounts.enabled(!NativeApp.flag("commandPending"));
      if (expense != null) {
        expense.enabled(!NativeApp.flag("commandPending"));
        income.enabled(!NativeApp.flag("commandPending"));
      }
    }

    List<NativeList.Row> categoryRows(String key) {
      List<NativeList.Row> rows = NativeList.items(NativeApp.array(key), NativeList.CATEGORY);
      if (rows.isEmpty())
        rows.add(
            new NativeList.Row(
                NativeList.STATUS, "empty", NativeApp.data("text", "Пока нет категорий"), false));
      return rows;
    }
  }

  void backRow(LinearLayout parent, Runnable action) {
    Context c = app.activity;
    LinearLayout row = NativeTheme.row(c);
    NativeTheme.add(parent, row, 44);
    TextView back = NativeTheme.iconButton(c, "M14 6l-6 6 6 6", "Обзор", action);
    row.addView(back, NativeTheme.lp(NativeTheme.dp(c, 40), NativeTheme.dp(c, 40)));
    TextView caption = NativeTheme.text(c, "Обзор", 14, "Arimo", NativeTheme.MUTED);
    LinearLayout.LayoutParams label = new LinearLayout.LayoutParams(-2, -1);
    label.leftMargin = NativeTheme.dp(c, 10);
    row.addView(caption, label);
    row.setOnClickListener(v -> action.run());
  }

  TextView heading(LinearLayout parent, String value) {
    return heading(parent, value, false);
  }

  CharSequence accountHeading() {
    android.text.SpannableString text =
        new android.text.SpannableString("Счета / " + NativeApp.string("selectedAssetName"));
    int flags = android.text.Spanned.SPAN_EXCLUSIVE_EXCLUSIVE;
    text.setSpan(new android.text.style.AbsoluteSizeSpan(16, true), 5, text.length(), flags);
    text.setSpan(new android.text.style.ForegroundColorSpan(NativeTheme.MUTED), 5, text.length(), flags);
    text.setSpan(new android.text.style.TypefaceSpan("sans-serif"), 5, text.length(), flags);
    return text;
  }

  TextView heading(LinearLayout parent, String value, boolean padded) {
    Context c = app.activity;
    LinearLayout wrapper = NativeTheme.column(c);
    if (padded) NativeTheme.horizontalPadding(wrapper, NativeTheme.PAGE_INSET);
    NativeTheme.gap(wrapper, 13);
    TextView title = NativeTheme.text(c, value, 32, "PTSerif", NativeTheme.INK);
    if (value.startsWith("Счета / ")) title.setText(accountHeading());
    NativeTheme.single(title);
    androidx.core.widget.TextViewCompat.setAutoSizeTextTypeUniformWithConfiguration(
        title, 20, 32, 1, android.util.TypedValue.COMPLEX_UNIT_DIP);
    NativeTheme.add(wrapper, title, 50);
    NativeTheme.line(wrapper, NativeTheme.LINE);
    NativeTheme.add(parent, wrapper, -2);
    return title;
  }

  private LinearLayout builtParent(LinearLayout parent) {
    for (Page p : built) if (p != null && p.view == parent) return parent;
    return null;
  }
}
