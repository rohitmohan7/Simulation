import java.awt.*;
import java.util.StringTokenizer;
import java.util.HashMap;
import java.util.Map;

class Arinc429Tx extends ChipElm {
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
    
    class ArincDat {
        int dat;
        int ssm;
        ArincDat(int dat, int ssm) {
            this.dat = dat;
            this.ssm = ssm;
        }
    }
    
    Map<Integer, ArincDat> arincMap = new HashMap<>();
    
    public native int gpioPort(int portIn);
    
    public native void registerCallback(int port_index, int pin); // Register self with index
    public native void unregisterCallback(int port_index, int pin); // Register self with index

    
    final int N_A = 0;
    final int N_B = 1;
    //boolean small_grid = false;

    int getDefaultFlags() { return 0; }
    public Arinc429Tx(int xx, int yy) { super(xx, yy); port1 = 0; port2 = 0; pinA = -1; pinB = -1; 
        /*flags |= (sim.smallGridCheckItem.getState()) ? FLAG_SMALL : 0;*/ }
    public Arinc429Tx(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    try {
		port1 = new Integer(st.nextToken()).intValue();
        port2 = new Integer(st.nextToken()).intValue();
        pinA = new Integer(st.nextToken()).intValue();
        pinB = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
            System.err.println("Arinc load Exception");
		port1 = 0; // port should map to QEMU GPIO chardev port!
        port2 = 0; // port should map to QEMU GPIO chardev port!
        pinA = -1;
        pinB = -1;
	    }
        if (port1 > 0 && pinA > -1) {
            port1_index = gpioPort(port1);
            registerCallback(port1_index, pinA);
            
           // registerCallback(port_index, cb_index);
        }
        
        if (port2 > 0 && pinB > -1) {
            if (port2 == port1) {
                port2_index = port1_index;
            } else {
                port2_index = gpioPort(port2);
            }
            registerCallback(port2_index, pinB);
        }
    }
    
    void draw(Graphics g) {
        super.draw(g);  // call parent draw if needed
        // Set font, color if desired
        g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
        g.setFont(new Font("Arial", Font.PLAIN, (flags & FLAG_SMALL) != 0 ? 10 : 15));

        // Draw text at some position relative to your component's coordinates
        if ((flags & FLAG_SMALL) != 0) {
            int y_t = y + 4;
            g.drawString("A429 Tx", x + 28, y_t);
            y_t += 6;
            for (Map.Entry<Integer, ArincDat> entry : arincMap.entrySet()) {
                y_t += 10;
                ArincDat data = entry.getValue();
                if (data.ssm > 1) {
                    g.setColor(Color.red);
                } else {
                    g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
                }
                
                g.drawString((Integer.toOctalString(entry.getKey()) + ": 0x" + (Integer.toHexString(
                        data.dat))), x + 13, y_t);
            }
        } else {
            int y_t = y;
            g.drawString("A429 Tx", x+65, y_t);
            y_t += 8;
            for (Map.Entry<Integer, ArincDat> entry : arincMap.entrySet()) {
                y_t += 18;
                ArincDat data = entry.getValue();
                if (data.ssm > 1) {
                    g.setColor(Color.red);
                } else {
                    g.setColor(sim.printableCheckItem.getState() ? Color.black : Color.white);
                }

                g.drawString((Integer.toOctalString(entry.getKey()) + ": 0x" + (Integer.toHexString(
                        data.dat))), x + 22, y_t);
            }
        }   
        
    }
    public EditInfo getEditInfo(int n) {
		if (n == 2)
			return new EditInfo("Port1", port1, 0, 65535);
        if (n == 3)
            return new EditInfo("Port2", port2, 0, 65535);
        if (n == 4) {
            return new EditInfo("pinA", pinA, 0, 31);
        }
        if (n == 5) {
            return new EditInfo("pinB", pinB, 0, 31);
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
        super.setEditValue(n, ei);
		/*if (n==3)
		PTX = ei.textf.getText();*/
		if (n == 2)
		    port1 = (int)ei.value;
        if (n == 3)
            port2 = (int) ei.value;
        if (n == 4)
            pinA = (int) ei.value;
        if (n == 5)
            pinB = (int) ei.value;
		
        if (port1 > 0 && pinA > -1) {
            port1_index = gpioPort(port1);
            // just incase unregistor prev callback
            if (prev_port1_index >= 0) {
                unregisterCallback(prev_port1_index, prev_pinA);
            }
            registerCallback(port1_index, pinA);
        } else if (port1_index > -1) {
            unregisterCallback(prev_port1_index, prev_pinA);
            port1_index = -1;
        }
        
        if (port2 > 0 && pinB > -1) {
            port2_index = gpioPort(port2);
            // just incase unregistor prev callback
            if (prev_port2_index >= 0) {
                unregisterCallback(prev_port2_index, prev_pinB);
            }
            registerCallback(port2_index, pinB);
        } else if (port2_index > -1) {
            unregisterCallback(prev_port2_index, prev_pinB);
            port2_index = -1;
        }
	}
    
    String dump() {
	    return super.dump() + " " + port1 + " " + port2 + " " + pinA + " " + pinB;
    }
    String getChipName() { return "Arinc Trcv"; }
    void setupPins() {
        System.err.println("Flags small: " + (flags & FLAG_SMALL));
	   // sizeX = (flags & FLAG_SMALL) != 0? 5: 4;
	   // sizeY = (flags & FLAG_SMALL) != 0? 5: 4;
        sizeX = 5;
        sizeY = 5;
	    pins = new Pin[2];
	    pins[N_A] = new Pin(1, SIDE_E, "A");
	    pins[N_B] = new Pin(3, SIDE_E, "B");
    }
    
    void delete() {
        if (port1_index >= 0) {
            unregisterCallback(port1_index, pinA);
        }
        
        if (port2_index >= 0) {
            unregisterCallback(port2_index, pinB);
        }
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
    
    boolean arincOut(int pin) {
        if (pin == this.pinA) {
            return true;
        } else {
            return false;
        }
    }
    
    void arincPut(int label, int dat, int ssm) {
        ArincDat dat_ssm = this.arincMap.get(label);
        if (dat_ssm != null) {
            if (dat_ssm.dat != dat || dat_ssm.ssm != ssm) {
                dat_ssm.dat = dat;
                dat_ssm.ssm = ssm;
            }
        } else {
            this.arincMap.put(label, new ArincDat(dat, ssm));
        }
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 2; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 205; }
}
    
