package com.vexa.mobile;

import android.os.Bundle;
import org.qtproject.qt.android.bindings.QtActivity;

public final class VexaActivity extends QtActivity {
  @Override
  public void onCreate(Bundle state) {
    super.onCreate(state);
    NativeApp.reconnect(this);
  }

  @Override
  public void onResume() {
    super.onResume();
    if (NativeApp.active(this)) NativeApp.send("snapshot");
  }

  @Override
  public void onDestroy() {
    NativeApp.detach(this);
    super.onDestroy();
  }

  @Override
  public boolean dispatchKeyEvent(android.view.KeyEvent event) {
    if (!NativeApp.active(this)) return super.dispatchKeyEvent(event);
    if (getWindow().superDispatchKeyEvent(event)) return true;
    if (event.getKeyCode() == android.view.KeyEvent.KEYCODE_BACK) {
      if (event.getAction() == android.view.KeyEvent.ACTION_UP && !event.isCanceled())
        onBackPressed();
      return true;
    }
    return false;
  }

  @Override
  public boolean dispatchGenericMotionEvent(android.view.MotionEvent event) {
    return NativeApp.active(this)
        ? getWindow().superDispatchGenericMotionEvent(event)
        : super.dispatchGenericMotionEvent(event);
  }

  @SuppressWarnings("deprecation")
  @Override
  public void onBackPressed() {
    if (!NativeApp.back()) super.onBackPressed();
  }
}
