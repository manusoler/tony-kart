package es.tonykart.pruebas;

import android.app.Activity;
import android.content.ComponentName;
import android.os.Bundle;
import android.util.Log;

// Arranque alternativo para la consola serie de emuladores sin un servidor ADB.
public final class Inicio extends Activity {
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        Bundle args = new Bundle();
        args.putString("consola", "si");
        args.putString("capturas", "si");
        args.putString("modo", getIntent().getStringExtra("modo"));
        try {
            boolean ok = startInstrumentation(new ComponentName(this, Carrera.class), null, args);
            Log.i("TonyPrueba", ok ? "TK_INICIO" : "TK_ERROR de inicio");
        } catch (RuntimeException ex) {
            Log.e("TonyPrueba", "TK_ERROR de inicio", ex);
        }
        finish();
    }
}
