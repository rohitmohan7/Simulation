import java.awt.*;
import java.util.StringTokenizer;
import java.util.HashMap;
import java.util.Map;

class Arinc429Rx extends ChipElm {
    // static block runs only once when the class is loaded
   /*  static {
       // System.load("C:\\Users\\rohitm\\Downloads\\tps1689.dll"); // Load DLL only once
       System.loadLibrary("tps1689");
    }*/
    
    //public native void initNative();
    // c calls
    int port1;
    int port1_index = -1;
    int pinA = -1;
    
    int port2;
    int port2_index = -1;
    int pinB = -1;
    int arincOutSize = 4; // To increment increase ediable size ...
    
    class ArincDat {
        boolean set;
        int label;
        int dat;
        int ssm;
        int sdi;
        boolean par;
        int rawdat;
        
        ArincDat() {
            this.set = false;
            this.label = 0;
            this.dat = 0;
            this.ssm = 0;
            this.par = false;
        }
        void setArincDat(int raw, int label, int sdi, int dat, int ssm, boolean parity) {
            this.label = label;
            this.dat = dat;
            this.ssm = ssm;
            this.set = true;
            this.par = parity;
            this.rawdat = raw;
        }
    }
    
    ArincDat[] arincOut = new ArincDat[arincOutSize]; // Creates an array of 5 integers, all initialized to 0
    
   //Map<Integer, ArincDat> arincMap = new HashMap<>();
    
    public native int gpioPort(int portIn);
    public native void setArinc(int portA_index, int portB_index, int arincInCount, int pinA, int pinB, int label, int sdi, int data, int ssm, boolean parity);
    
  //  public native void registerCallback(int port_index, int pin); // Register self with index
  //  public native void unregisterCallback(int port_index, int pin); // Register self with index

    
    final int N_A = 0;
    final int N_B = 1;
    //boolean small_grid = false;

    int getDefaultFlags() { return 0; }
    public Arinc429Rx(int xx, int yy) { super(xx, yy); port1 = 0; port2 = 0; pinA = -1; pinB = -1; 
        /*flags |= (sim.smallGridCheckItem.getState()) ? FLAG_SMALL : 0;*/
        for (int i = 0; i < arincOut.length; i++) {
            arincOut[i] = new ArincDat();
        }
    }
    public Arinc429Rx(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    for (int i = 0; i < arincOut.length; i++) {
        arincOut[i] = new ArincDat();
    }
    try {
		port1 = new Integer(st.nextToken()).intValue();
        port2 = new Integer(st.nextToken()).intValue();
        pinA = new Integer(st.nextToken()).intValue();
        pinB = new Integer(st.nextToken()).intValue();
     /*   for (int i =0; i< arincOutSize; i++) {
            int val = new Integer(st.nextToken()).intValue();
            if (val > 0) {
                arincOut[i].setArincDat(val, (val & 0xFF), ((val >> 8) & 0x3), ((val >> 10) & 0x3FFFF), ((val >> 29) & 0x3), 
                   ((val >> 31) & 0x1)==1);
            } else {
                break;
            } 
        }*/
	    } catch (Exception e) {
            System.err.println("Arinc load Exception");
		port1 = 0; // port should map to QEMU GPIO chardev port!
        port2 = 0; // port should map to QEMU GPIO chardev port!
        pinA = -1;
        pinB = -1;
	    }
        if (port1 > 0 && pinA > -1) {
            port1_index = gpioPort(port1);
           // registerCallback(port1_index, pinA);
        }
        
        if (port2 > 0 && pinB > -1) {
            if (port2 == port1) {
                port2_index = port1_index;
            } else {
                port2_index = gpioPort(port2);
            }
            //registerCallback(port2_index, pinB);
        }
/*
        for (int i =0; i< arincOutSize; i++) {
            if (arincOut[i].rawdat == 0) {
                break;
            }
            setArinc(port1_index, port2_index, i, pinA, pinB, arincOut[i].label, arincOut[i].sdi, arincOut[i].dat, arincOut[i].ssm, arincOut[i].par);
        }*/
    }
    
    void draw(Graphics g) {
        super.draw(g);  // call parent draw if needed
        // Set font, color if desired
        g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
        g.setFont(new Font("Arial", Font.PLAIN, (flags & FLAG_SMALL) != 0 ? 10 : 15));
        
        if (arincOut == null) {
            return;
        }
        
        // Draw text at some position relative to your component's coordinates
        if ((flags & FLAG_SMALL) != 0) {
            int y_t = y + 4;
            g.drawString("A429 Rx", x + 28, y_t);
            y_t += 6;
            for (int i = 0; i < arincOutSize; i++) {
                if (arincOut[i].set == false) {
                    //continue;
                    break;
                } 
                
                y_t += 10;
                if (arincOut[i].ssm > 1) {
                    g.setColor(Color.red);
                } else {
                    g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
                }
                
                g.drawString((Integer.toOctalString(arincOut[i].label)) + ": 0x" + (Integer.toHexString(
                    arincOut[i].dat)), x + 13, y_t);
            }
        } else {
            int y_t = y;
            g.drawString("A429 Rx", x+65, y_t);
            y_t += 8;
            for (int i = 0; i < arincOutSize; i++) {
                if (arincOut[i].set == false) {
                    //continue;
                    break;
                }
                y_t += 18;
                if (arincOut[i].ssm > 1) {
                    g.setColor(Color.red);
                } else {
                    g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
                }

                g.drawString((Integer.toOctalString(arincOut[i].label) + ": 0x" + (Integer.toHexString(
                    arincOut[i].dat))), x + 22, y_t);
            }
        }
    }
    public EditInfo getEditInfo(int n) {
		if (n == 1)
			return new EditInfo("Port1", port1, 0, 65535);
        if (n == 2)
            return new EditInfo("Port2", port2, 0, 65535);
        if (n == 3) {
            return new EditInfo("pinA", pinA, 0, 31);
        }
        if (n == 4) {
            return new EditInfo("pinB", pinB, 0, 31);
        }
        if (n > 4 && n < (5+ arincOutSize)) {
            return new EditInfo(("dat" + (n-4)), arincOut[n - 5].rawdat/*, 0, 0x7FFFFFFF*/);
        }
	    return super.getEditInfo(n);
	}
    void getInfo(String arr[]) {
        //super.getInfo(arr); // TBD add p ort info
        arr[0] = "port1 = "+ port1;
        arr[1] = "port2 = "+ port2;
        arr[2] = "pinA = " + pinA;
        arr[3] = "pinB = " + pinB;
	}
    
    public void setEditValue(int n, EditInfo ei) {
        int prev_port1_index = port1_index;
        int prev_port2_index = port2_index;
        int prev_pinA = pinA;
        int prev_pinB = pinB;
        
        if (n==0) {
            super.setEditValue(n, ei);
        }
		/*if (n==3)
		PTX = ei.textf.getText();*/
		if (n == 1)
		    port1 = (int)ei.value;
        if (n == 2)
            port2 = (int) ei.value;
        if (n == 3)
            pinA = (int) ei.value;
        if (n == 4)
            pinB = (int) ei.value;
        if (n > 4 && n < (5+ arincOutSize)) {
           // arincOut[n-5] = (int) ei.value;
           // arincOutSet[n - 5] = true;
           int val = ei.ivalue;
           // to do parity
           if (val > 0) {
                arincOut[n-5].setArincDat(val, (val & 0xFF), ((val >> 8) & 0x3), ((val >> 10) & 0x3FFFF), ((val >> 29) & 0x3), 
                   ((val >> 31) & 0x1)==1);
                setArinc(port1_index, port2_index, n-5, pinA, pinB, arincOut[n - 5].label, arincOut[n - 5].sdi, arincOut[n - 5].dat, arincOut[n - 5].ssm, arincOut[n - 5].par);
           }
        
           // System.out.println("Setting Arinc Out!");
        }
		
        if (port1 > 0 && pinA > -1) {
            port1_index = gpioPort(port1);
/*
            // just incase unregistor prev callback
            if (prev_port1_index >= 0) {
                unregisterCallback(prev_port1_index, prev_pinA);
            }
            registerCallback(port1_index, pinA);
*/
        } else if (port1_index > -1) {
         //   unregisterCallback(prev_port1_index, prev_pinA);
            port1_index = -1;
        }
        
        if (port2 > 0 && pinB > -1) {
            port2_index = gpioPort(port2);
            // just incase unregistor prev callback
/*            if (prev_port2_index >= 0) {
                unregisterCallback(prev_port2_index, prev_pinB);
            }
            registerCallback(port2_index, pinB);*/
        } else if (port2_index > -1) {
            //unregisterCallback(prev_port2_index, prev_pinB);
            port2_index = -1;
        }
	}
    
    String dump() {
        String dumpstr = super.dump() + " " + port1 + " " + port2 + " " + pinA + " " + pinB;
        for(int i =0; i<arincOutSize; i++) {
            dumpstr += " " + arincOut[i].rawdat;
        }
	    return dumpstr;
    }
    String getChipName() { return "Arinc Rx"; }
    void setupPins() {
       // System.err.println("Flags small: " + (flags & FLAG_SMALL));
	   // sizeX = (flags & FLAG_SMALL) != 0? 5: 4;
	   // sizeY = (flags & FLAG_SMALL) != 0? 5: 4;
        sizeX = 5;
        sizeY = 5;
	    pins = new Pin[2];
	    pins[N_A] = new Pin(1, SIDE_E, "A");
	    pins[N_B] = new Pin(3, SIDE_E, "B");
    }
    
    void delete() {
      /*  if (port1_index >= 0) {
            unregisterCallback(port1_index, pinA);
        }
        
        if (port2_index >= 0) {
            unregisterCallback(port2_index, pinB);
        }
      */
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return false; }
    
    void stamp() {

     sim.stampNonLinear(nodes[N_A]);
     sim.stampNonLinear(nodes[N_B]);
    }

    void startIteration() {      
        
    }
    void doStep() {
    
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 2; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 206; }
}
    
