// Test of examples/08_bank in JKCEMU with the M049 in slot 08. Run via run.py.
import java.awt.event.KeyEvent;
import java.io.File;
import javax.imageio.ImageIO;
import jkcemu.base.*;
import jkcemu.file.*;

public class BankTest {
    static EmuThread t;
    static ScreenFrm f;
    static String out;
    static int errors;

    static void tap(char c) throws Exception {
        if (c == '\n') t.keyPressed(new KeyEvent(f, KeyEvent.KEY_PRESSED, 0, 0, KeyEvent.VK_ENTER, c));
        else t.keyTyped(c);
        Thread.sleep(200); t.keyReleased(); Thread.sleep(600);
        if (c == '\n') Thread.sleep(6000);              // CAOS scrolls slowly
    }
    static void type(String s) throws Exception {
        for (char c : s.toCharArray()) tap(c);
    }
    static void snap(String name) throws Exception {
        Thread.sleep(500);
        ImageIO.write(f.createSnapshot(), "png", new File(out, name + ".png"));
    }
    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok     " : "FAIL ") + what);
        if (!ok) errors++;
    }
    static int mem(int a) { return t.getMemByte(a, false) & 0xFF; }
    static int result() throws Exception {
        for (int i = 0; i < 120 && mem(0x3E00) == 0; i++) Thread.sleep(500);
        return mem(0x3E00);
    }

    public static void main(String[] args) throws Exception {
        String sys = args[0];
        out = args[1];
        boolean kc4 = sys.equals("KC85_4");
        jkcemu.Main.main(new String[0]);
        for (int i = 0; i < 40 && (f = jkcemu.Main.getScreenFrm()) == null; i++) Thread.sleep(200);
        Thread.sleep(2000);
        f.fireReset(true);
        Thread.sleep(4000);
        t = f.getEmuThread();
        Thread.sleep(3000); tap('\n');

        // 1. program loaded as KCC, it opens the module itself
        if (kc4) t.setMemByte(0x4000, 0xA5);
        StringBuilder msg = new StringBuilder();
        FileInfo.createLoadData(new File(args[2])).loadIntoMemory(t, msg);
        type("bank\n");
        check("KCC: all banks and the bank boundary correct (" + result() + "/30)", result() == 30);
        snap(sys + "_1_kcc");
        tap(' ');
        Thread.sleep(2000);
        check("KCC: module off afterwards", mem(0x4000) != 'K');
        if (kc4) check("KCC: RAM at 4000h back, content preserved", mem(0x4000) == 0xA5);

        // 2. start directly from the ROM without a previously loaded program
        for (int a = 0x200; a < 0x1000; a++) t.setMemByte(a, 0);
        t.setMemByte(0x3E00, 0);
        if (kc4) type("switch 4 0\n");
        type("switch 8 41\n");
        check("ROM: header of bank 0 visible at 4000h", mem(0x4000) == 'K' && mem(0x4004) == 'M');
        type("bank\n");
        check("ROM: started from the module, everything correct (" + result() + "/30)", result() == 30);
        snap(sys + "_2_rom");
        tap(' ');
        Thread.sleep(2000);
        check("ROM: module off afterwards", mem(0x4000) != 'K');
        System.exit(errors == 0 ? 0 : 1);
    }
}
