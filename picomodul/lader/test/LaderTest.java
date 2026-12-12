// Test des PICO-Laders in JKCEMU: Attrappen-ROM als Modul M025 in Schacht 08,
// das ROM-Image BANK.ROM als M049 in Schacht 0C.
// Aufruf ueber run.py.
import java.awt.event.KeyEvent;
import java.io.File;
import java.nio.file.Files;
import javax.imageio.ImageIO;
import jkcemu.base.*;

public class LaderTest {
    static EmuThread t;
    static ScreenFrm f;
    static String out;
    static int errors;

    static void tap(char c) throws Exception {
        if (c == '\n') t.keyPressed(new KeyEvent(f, KeyEvent.KEY_PRESSED, 0, 0, KeyEvent.VK_ENTER, c));
        else t.keyTyped(c);
        Thread.sleep(200); t.keyReleased(); Thread.sleep(600);
        if (c == '\n' || c == ' ') Thread.sleep(8000);         // CAOS scrollt langsam
    }
    static void type(String s) throws Exception {
        for (char c : s.toCharArray()) tap(c);
    }
    static void snap(String name) throws Exception {
        Thread.sleep(1500);
        ImageIO.write(f.createSnapshot(), "png", new File(out, name + ".png"));
    }
    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok     " : "FEHLER ") + what);
        if (!ok) errors++;
    }
    static boolean loaded(String kcc) throws Exception {
        byte[] d = Files.readAllBytes(new File(out, kcc).toPath());
        int begin = (d[17] & 0xFF) | (d[18] & 0xFF) << 8;
        int end = (d[19] & 0xFF) | (d[20] & 0xFF) << 8;
        for (int a = begin; a < end; a++)
            if ((t.getMemByte(a, false) & 0xFF) != (d[128 + a - begin] & 0xFF)) return false;
        return true;
    }

    public static void main(String[] args) throws Exception {
        String sys = args[0];
        out = args[1];
        jkcemu.Main.main(new String[0]);
        for (int i = 0; i < 40 && (f = jkcemu.Main.getScreenFrm()) == null; i++) Thread.sleep(200);
        Thread.sleep(2000);
        f.fireReset(true);
        Thread.sleep(4000);
        t = f.getEmuThread();

        Thread.sleep(3000); tap('\n'); Thread.sleep(2000);

        if (!sys.equals("KC85_2")) type("switch 2 0\n");   // BASIC-ROM weg von C000h
        type("switch 8 c1\n");
        snap(sys + "_1_switch");
        check("Menuewort im Modul bei C000h",
              t.getMemByte(0xC000, false) == 0x7F && t.getMemByte(0xC002, false) == 'P');
        type("menu\n");
        snap(sys + "_2_menu");

        type("pico\n");
        snap(sys + "_3_seite1");
        tap(' ');
        snap(sys + "_4_seite2");
        check("vor dem Laden steht HELLO nicht im RAM", !loaded("HELLO.KCC"));
        tap('1');
        snap(sys + "_5_geladen");
        check("Datei von Seite 2 vollstaendig geladen", loaded("HELLO.KCC"));
        type("hello\n");
        snap(sys + "_6_hello");

        type("pico\n");
        Thread.sleep(12000);                    // Liste fertig
        tap('1');
        snap(sys + "_7_auto");
        check("Selbststart ausgefuehrt", t.getMemByte(0x0300, false) == 0x5A);

        type("pico\n");
        Thread.sleep(12000);                    // Liste fertig
        tap('2');
        snap(sys + "_8_bereich");
        check("Ziel C000h abgelehnt, Modul-ROM unveraendert", t.getMemByte(0xC000, false) == 0x7F);

        type("pico\n");
        Thread.sleep(12000);                    // Liste fertig
        tap('3');
        snap(sys + "_9_ram");
        check("Datei nach 6000h " + (sys.equals("KC85_4") ? "geladen" : "ohne RAM nicht geladen"),
              loaded("HOCH.KCC") == sys.equals("KC85_4"));

        t.setMemByte(0x3E00, 0);
        type("pico\n");
        Thread.sleep(12000);                    // Liste fertig
        tap('4');
        for (int i = 0; i < 120 && t.getMemByte(0x3E00, false) == 0; i++) Thread.sleep(500);
        snap(sys + "_11_rom");
        check("ROM-Image gestartet, alle Baenke richtig", t.getMemByte(0x3E00, false) == 30);
        tap(' ');
        Thread.sleep(8000);

        type("pico\n\n");
        type("menu\n");
        snap(sys + "_10_ende");
        System.exit(errors == 0 ? 0 : 1);
    }
}
