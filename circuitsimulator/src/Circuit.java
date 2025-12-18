// Circuit.java (c) 2005,2008 by Paul Falstad, www.falstad.com

import java.io.InputStream;
import java.awt.*;
import java.awt.image.*;
import java.applet.Applet;
import java.util.Vector;
import java.io.File;
import java.util.Random;
import java.util.Arrays;
import java.lang.Math;
import java.net.URL;
import java.awt.event.*;
import java.io.FilterInputStream;
import java.io.ByteArrayOutputStream;
import java.util.StringTokenizer;
import java.text.DecimalFormat;
import java.text.NumberFormat;
import java.lang.reflect.Constructor;
import java.lang.reflect.Method;

public class Circuit extends Applet implements ComponentListener {
    static CirSim ogf;
    boolean finished = false;

    void destroyFrame() {
	if (ogf != null)
	    ogf.dispose();
	ogf = null;
	repaint();
	finished = true;
    }
    boolean started = false;
    public void init() {
	addComponentListener(this);
    }

  //public static void main(String args[]) {
//ogf = new CirSim(null);
//ogf.init();
  //}
	 // -------------- main entrypoint for headless mode --------------
    public static void main(String[] args) {
	// run headless
	CirSim sim = new CirSim(null);
	// parse args
	for (int i = 0; i < args.length; i++) {
	    String a = args[i];
	    if ("--headless".equals(a)) {
		//CirSim.headless = true;
	    } else if ("--circuit".equals(a) && i+1 < args.length) {
		sim.startCircuit = args[++i];
	    } else if ("--help".equals(a) || "-h".equals(a)) {
		System.out.println("Usage: java CirSim [--headless] [--circuit <path>]");
		System.out.println("  --headless        Run without GUI (terminal only)");
		System.out.println("  --circuit <path>  Load circuit file when running headless");
		return;
	    } else {
		System.out.println("Unrecognized arg: " + a);
		System.out.println("Use --help for usage.");
		return;
	    }
	}
//
	//if (!CirSim.headless) {
	//    System.out.println("CirSim: no --headless specified. GUI start is unchanged; run this program embedded as before.");
	//    System.out.println("If you want headless mode, run with --headless [--circuit <path>].");
	//    //return;
	//}

	
	// initHeadless will be called from init() because HEADLESS true
	sim.init();
    }
    // ------------------------------------------------
    
    public void showFrame() {
	if ( finished )
	{
	    repaint();
	    return;
	}
	if (ogf == null) {
	    started = true;
	    ogf = new CirSim(this);
	    ogf.init();
	}
	ogf.setVisible(true);
	repaint();
    }

    public void hideFrame() {
	if ( finished )
	    return;
	ogf.setVisible(false);
	repaint();
    }

    public void toggleSwitch(int x) { ogf.toggleSwitch(x); }
    
    public void paint(Graphics g) {
	String s = "Applet is open in a separate window.";
	if ( ogf != null && !ogf.isVisible() )
	    s = "Applet window is hidden.";
	if (!started)
	    s = "Applet is starting.";
	else if (ogf == null || finished)
	    s = "Applet is finished.";
	else if (ogf != null && ogf.useFrame)
	    ogf.triggerShow();
	g.drawString(s, 10, 30);
    }
    
    public void componentHidden(ComponentEvent e){}
    public void componentMoved(ComponentEvent e){}
    public void componentShown(ComponentEvent e) { showFrame(); }
    public void componentResized(ComponentEvent e) {
	if (ogf != null)
	    ogf.componentResized(e);
    }
    
    public void destroy() {
	if (ogf != null)
	    ogf.dispose();
	ogf = null;
	repaint();
    }
};

