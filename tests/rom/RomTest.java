// Startet ein ROM-Image vom M049 (Schacht 08) in JKCEMU. Aufruf:
//   RomTest SYSTEM AUSGABEORDNER SCHRITT...
// Schritte: type:TEXT (\n = Enter), wait:MS, snap:NAME, expect:ADRHEX=WERTHEX
import java.awt.event.KeyEvent;
import java.io.File;
import javax.imageio.ImageIO;
import jkcemu.base.*;

public class RomTest {
    static EmuThread t;
    static ScreenFrm f;

    static void tap(char c) throws Exception {
        if (c == '\n') t.keyPressed(new KeyEvent(f, KeyEvent.KEY_PRESSED, 0, 0, KeyEvent.VK_ENTER, c));
        else t.keyTyped(c);
        Thread.sleep(200); t.keyReleased(); Thread.sleep(600);
        if (c == '\n') Thread.sleep(4000);              // CAOS scrollt langsam
    }
    static int mem(int a) { return t.getMemByte(a, false) & 0xFF; }

    public static void main(String[] args) throws Exception {
        String sys = args[0], out = args[1];
        int errors = 0;
        jkcemu.Main.main(new String[0]);
        for (int i = 0; i < 40 && (f = jkcemu.Main.getScreenFrm()) == null; i++) Thread.sleep(200);
        Thread.sleep(2000);
        f.fireReset(true);
        Thread.sleep(4000);
        t = f.getEmuThread();
        Thread.sleep(3000); tap('\n');
        if (sys.equals("KC85_4")) for (char c : "switch 4 0\n".toCharArray()) tap(c);
        for (char c : "switch 8 41\n".toCharArray()) tap(c);
        for (int i = 2; i < args.length; i++) {
            String[] step = args[i].split(":", 2);
            if (step[0].equals("type")) {
                for (char c : step[1].replace("\\n", "\n").toCharArray()) tap(c);
            } else if (step[0].equals("wait")) {
                Thread.sleep(Integer.parseInt(step[1]));
            } else if (step[0].equals("snap")) {
                ImageIO.write(f.createSnapshot(), "png", new File(out, sys + "_" + step[1] + ".png"));
            } else if (step[0].equals("expect")) {
                String[] p = step[1].split("=");
                int got = mem(Integer.parseInt(p[0], 16)), want = Integer.parseInt(p[1], 16);
                System.out.printf("%s Speicher %s = %02X (soll %02X)%n", got == want ? "ok    " : "FEHLER", p[0], got, want);
                if (got != want) errors++;
            }
        }
        System.exit(errors == 0 ? 0 : 1);
    }
}
