package es.tonykart.pruebas;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.graphics.Bitmap;
import android.opengl.EGL14;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.opengl.GLES30;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Base64;
import android.util.Log;
import java.io.ByteArrayOutputStream;
import java.lang.reflect.Method;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.zip.CRC32;

// Prueba el APK firmado que está instalado. No abre la actividad ni escribe en sus preferencias.
public final class Carrera extends Instrumentation {
    private static final int W = 640, H = 320;
    private EGLDisplay display = EGL14.EGL_NO_DISPLAY;
    private EGLSurface surface = EGL14.EGL_NO_SURFACE;
    private EGLContext egl = EGL14.EGL_NO_CONTEXT;
    private Class<?> tony;
    private Method touch, render, pcm, needsFrame;
    private boolean capture, console, routes;
    private final short[] sound = new short[384];
    private int peak;

    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        capture = args != null && "si".equals(args.getString("capturas"));
        console = args != null && "si".equals(args.getString("consola"));
        routes = args != null && "pistas".equals(args.getString("modo"));
        start();
    }
    private void report(String text) {
        if (console) {
            for (int i = 0; i < text.length();) {
                int end = Math.min(i + 3000, text.length());
                if (end < text.length() && text.lastIndexOf('\n', end) > i)
                    end = text.lastIndexOf('\n', end) + 1;
                Log.i("TonyPrueba", text.substring(i, end));
                i = end;
            }
            return;
        }
        Bundle state = new Bundle();
        state.putString(REPORT_KEY_STREAMRESULT, "\n" + text + "\n");
        sendStatus(1, state);
    }
    private static void check(boolean ok, String phase) {
        if (!ok) throw new AssertionError(phase);
    }
    private void context() {
        display = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY);
        int[] version = new int[2];
        check(EGL14.eglInitialize(display, version, 0, version, 1), "eglInitialize");
        int[] attrs = {EGL14.EGL_SURFACE_TYPE, EGL14.EGL_PBUFFER_BIT,
                       EGL14.EGL_RENDERABLE_TYPE, 0x40, EGL14.EGL_RED_SIZE, 8,
                       EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8, EGL14.EGL_DEPTH_SIZE, 16,
                       EGL14.EGL_NONE};
        int[] count = new int[1];
        EGLConfig[] cfg = new EGLConfig[1];
        check(EGL14.eglChooseConfig(display, attrs, 0, cfg, 0, 1, count, 0) && count[0] > 0, "eglChooseConfig");
        egl = EGL14.eglCreateContext(display, cfg[0], EGL14.EGL_NO_CONTEXT,
                new int[]{EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE}, 0);
        surface = EGL14.eglCreatePbufferSurface(display, cfg[0],
                new int[]{EGL14.EGL_WIDTH, W, EGL14.EGL_HEIGHT, H, EGL14.EGL_NONE}, 0);
        check(EGL14.eglMakeCurrent(display, surface, surface, egl), "eglMakeCurrent");
        report("TK_GL " + GLES30.glGetString(GLES30.GL_VERSION) + " / " + GLES30.glGetString(GLES30.GL_RENDERER));
    }
    private void release() {
        if (display == EGL14.EGL_NO_DISPLAY) return;
        EGL14.eglMakeCurrent(display, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT);
        if (surface != EGL14.EGL_NO_SURFACE) EGL14.eglDestroySurface(display, surface);
        if (egl != EGL14.EGL_NO_CONTEXT) EGL14.eglDestroyContext(display, egl);
        EGL14.eglTerminate(display);
    }
    // Solo se accede a los métodos JNI declarados en la propia clase Tony.
    private Method nativeMethod(String name, Class<?>... types) throws Exception {
        Method m = tony.getDeclaredMethod(name, types);
        m.setAccessible(true);
        return m;
    }
    private void tap(int x, int y) throws Exception {
        for (int action = 0; action < 2; action++)
            touch.invoke(null, action, 0, x / 960f, y / 480f);
    }
    private static int little(byte[] data, int at) {
        return ByteBuffer.wrap(data, at, 4).order(ByteOrder.LITTLE_ENDIAN).getInt();
    }
    private static void validate(byte[] bytes) {
        check(bytes != null && bytes.length > 95 && little(bytes, 0) == 0x01414b54, "cabecera del perfil");
        CRC32 crc = new CRC32();
        crc.update(bytes, 0, bytes.length - 4);
        check((int)crc.getValue() == little(bytes, bytes.length - 4), "CRC del perfil");
    }
    private byte[] frame() throws Exception {
        byte[] bytes = (byte[])render.invoke(null);
        pcm.invoke(null, (Object)sound);
        for (short sample : sound) peak = Math.max(peak, Math.abs((int)sample));
        check(GLES30.glGetError() == GLES30.GL_NO_ERROR, "error al dibujar");
        if (bytes != null) validate(bytes);
        return bytes;
    }
    private void picture(String label) {
        ByteBuffer pixels = ByteBuffer.allocateDirect(W * H * 4);
        GLES30.glReadPixels(0, 0, W, H, GLES30.GL_RGBA, GLES30.GL_UNSIGNED_BYTE, pixels);
        check(GLES30.glGetError() == GLES30.GL_NO_ERROR, "lectura de imagen");
        int bright = 0, dark = 0;
        for (int i = 0; i < W * H * 4; i += 4) {
            int v = pixels.get(i) & 255;
            if (v > 160) bright++;
            if (v < 90) dark++;
        }
        check(bright > 400 && dark > 400, "imagen sin contraste en " + label);
        report("TK_VISTA " + label + " " + bright + " " + dark);
        if (!capture) return;
        ByteBuffer rows = ByteBuffer.allocateDirect(W * H * 4);
        for (int i = H - 1; i >= 0; i--) {
            pixels.position(i * W * 4);
            pixels.limit((i + 1) * W * 4);
            rows.put(pixels);
        }
        rows.rewind();
        Bitmap bitmap = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        bitmap.copyPixelsFromBuffer(rows);
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        check(bitmap.compress(Bitmap.CompressFormat.JPEG, 95, out), "JPEG");
        bitmap.recycle();
        byte[] image = out.toByteArray();
        CRC32 crc = new CRC32();
        crc.update(image);
        String coded = Base64.encodeToString(image, Base64.NO_WRAP);
        StringBuilder text = new StringBuilder("TK_IMAGEN " + label + " " + crc.getValue() + "\n");
        for (int i = 0; i < coded.length(); i += 120)
            text.append("TKJ").append(coded, i, Math.min(i + 120, coded.length())).append('\n');
        report(text.append("TK_FIN_IMAGEN ").append(label).toString());
    }
    private void visit() throws Exception {
        for (int id = 0; id < 8; id++) {
            tap(183, 385);
            tap(535 + (id % 4) * 112, 111 + (id / 4) * 75);
            tap(554 + (id % 3) * 149, 263 + (id % 6 / 3) * 66);
            tap(887, 33);
            tap(260, 308);
            tap(216, 263);
            tap(id < 4 ? 130 : 332, 151 + 52 * (id % 4));
            tap(730, 442);
            if (id == 0) tap(385, 364);
            byte[] state = frame();
            check(state != null && little(state, 15) == id + 1 && state[14] == id &&
                  state[4] == id && state[5] == id % 6, "selección de la pista " + id);
            picture("pista" + (id + 1));
            tap(870, 428);
            frame();
            check((Boolean)needsFrame.invoke(null), "parrilla de la pista " + id);
            nativeMethod("paused").invoke(null);
            check(!(Boolean)needsFrame.invoke(null), "pausa de la pista " + id);
            tap(579, 339); // Salir
            tap(375, 297); // Confirmar, a la izquierda
            // Salir de una carrera suelta lleva a los circuitos: de ahí al modo y a la portada.
            check(!(Boolean)nativeMethod("back").invoke(null), "salida a los circuitos");
            check(!(Boolean)nativeMethod("back").invoke(null), "vuelta al modo");
            check((Boolean)nativeMethod("back").invoke(null), "vuelta a portada");
        }
        report("TK_OCHO_PISTAS_OK");
    }
    private void play() throws Exception {
        Context target = getTargetContext();
        check(target.getPackageName().equals("es.tonykart.almeria"), "paquete objetivo");
        String stored = target.getSharedPreferences("tony", Context.MODE_PRIVATE).getString("progreso", "");
        if (stored != null && !stored.isEmpty()) {
            byte[] previous = Base64.decode(stored, Base64.NO_WRAP);
            validate(previous);
            report("TK_LECTURA piloto=" + previous[4] + " coche=" + previous[5] + " salidas=" + little(previous, 15));
        }
        context();
        tony = Class.forName("es.tonykart.almeria.Tony", true, target.getClassLoader());
        touch = nativeMethod("touch", int.class, int.class, float.class, float.class);
        render = nativeMethod("render");
        pcm = nativeMethod("pcm", short[].class);
        needsFrame = nativeMethod("needsFrame");
        check((Boolean)nativeMethod("init", byte[].class, byte[].class).invoke(null, new byte[0], new byte[0]), "inicio del motor");
        nativeMethod("size", int.class, int.class, int.class, int.class, int.class, int.class)
                .invoke(null, W, H, 0, 0, 0, 0);
        check(frame() == null, "perfil inicial");
        if (routes) {
            visit();
            return;
        }
        tap(183, 385); // Garaje
        tap(871, 185); // Indalín
        tap(853, 263); // Fórmula
        byte[] garage = frame();
        check(garage != null && garage[4] == 7 && garage[5] == 2, "combinación");
        report("TK_GARAJE Indalín y Fórmula");
        tap(887, 33);
        tap(260, 308);
        check(!(Boolean)needsFrame.invoke(null), "selector de modo");
        tap(216, 263); // Carrera rápida
        tap(123, 405); // Paseo
        tap(730, 442);
        tap(385, 364); // Omitir tutorial
        byte[] start = frame();
        check(start != null && start[10] == 0 && start[12] == 0 && little(start, 15) == 1, "inicio de carrera");
        tap(870, 428); // Saltar panorámica
        frame();
        nativeMethod("paused").invoke(null);
        check(!(Boolean)needsFrame.invoke(null), "pausa");
        check(!(Boolean)nativeMethod("back").invoke(null) && (Boolean)needsFrame.invoke(null), "reanudación");
        report("TK_PARRILLA Pausa y reanudación correctas");
        long zero = SystemClock.elapsedRealtime();
        for (int index = 0; index < 1800; ++index) {
            long before = SystemClock.elapsedRealtime();
            tap(888, 306); // Usar el objeto disponible
            byte[] done = frame();
            if (index % 100 == 0) report("TK_FOTOGRAMA " + index + " +" + (before - zero) + " ms");
            if (index == 64) picture("carrera");
            if (done != null) {
                check(done[87] >= 1 && done[87] <= 8 && done[4] == 7 && done[5] == 2, "resultado");
                check(peak > 30, "audio");
                picture("meta");
                report("TK_TRES_VUELTAS puesto=" + done[87] + " fotogramas=" + index + " pico=" + peak);
                return;
            }
            // El reloj real sigue avanzando. Una cadencia baja reduce el coste en emuladores por software.
            long rest = 167 - (SystemClock.elapsedRealtime() - before);
            if (rest > 0) SystemClock.sleep(rest);
        }
        throw new AssertionError("El kart no llegó a la meta en el tiempo previsto");
    }
    @Override public void onStart() {
        int result = Activity.RESULT_OK;
        Bundle status = new Bundle();
        try {
            play();
            status.putString(REPORT_KEY_STREAMRESULT, "\nTK_ANDROID_OK\n");
        } catch (Throwable ex) {
            result = Activity.RESULT_CANCELED;
            status.putString(REPORT_KEY_STREAMRESULT, "\nTK_ERROR " + Log.getStackTraceString(ex));
        } finally {
            release();
            if (console) report(status.getString(REPORT_KEY_STREAMRESULT));
            finish(result, status);
        }
    }
}
