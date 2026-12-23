package com.cutthroatcarnivore.ccmania;

import android.os.Bundle;
import android.view.WindowManager;
import java.io.File;
import org.libsdl.app.SDLActivity;

public class MainActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "main"};
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        File home = getExternalFilesDir(null);
        if (home == null) home = getFilesDir();
        nativeSetenv("CC_MOBILE_ZIP", getPackageCodePath());
        nativeSetenv("CC_MOBILE_HOME", home.getAbsolutePath());
        WindowManager.LayoutParams p = getWindow().getAttributes();
        if (android.os.Build.VERSION.SDK_INT >= 28)
            p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        getWindow().setAttributes(p);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
}
