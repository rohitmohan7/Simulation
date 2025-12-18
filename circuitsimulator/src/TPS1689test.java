import java.awt.*;
import java.util.StringTokenizer;

class Tps1689Test extends ChipElm {
    // static block runs only once when the class is loaded
   /*  static {
       // System.load("C:\\Users\\rohitm\\Downloads\\tps1689.dll"); // Load DLL only once
       System.loadLibrary("tps1689");
    }*/
    
    //public native void initNative();
    // c calls
    int port;
    public native int loadCb(int port_index); // This maps to C function Java_NativeLoader_loadCb
    public native void delCb(int port_index, int index);
    public native void updateCb(int port_index, int index, double Vin, double Vout, double VinCurr);
    public native void updateCbAddr(int port_index, int index, int addr);
    public native int i2cPort(int portIn);
   
    int port_index = -1;
    private int cb_index;
    private double prev_Vin = 0.0;
    private double prev_Vout = 0.0;
    private double prev_VinCurr = 0.0;
    
    private double prev_Addr0Curr = 0.0;
    private double prev_Addr1Curr = 0.0;
    
    private CircuitElm vInConnect = null;
    private CircuitElm addr0Connect = null;
    private CircuitElm addr1Connect = null;
    
    private int addr0State = 0;
    private int addr1State = 0;
    
    private boolean out = false; // Field to be set from native
    
    public native void registerCallback(int port_index, int cbIndex); // Register self with index
    public native void unregisterCallback(int port_index, int cbIndex); // Register self with index
    
    static boolean init  = false;
    boolean checkaddr  = false;
    private int cbAddr=0x40; // default address
    
    final int FLAG_RESET = 2;
    final int N_VIN = 0;
    final int N_OUT = 1;
    static final int N_ADDR0 = 2;
    static final int N_ADDR1 = 3;

    int getDefaultFlags() { return FLAG_RESET; }
    public Tps1689Test(int xx, int yy) { super(xx, yy); port = 0; }
    public Tps1689Test(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    try {
		port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		port = 0; // port should map to QEMU GPIO chardev port!
	    }
        if (port > 0) {
            port_index = i2cPort(port);
            cb_index = loadCb(port_index);
            registerCallback(port_index, cb_index);
        }
    }
    public EditInfo getEditInfo(int n) {
		/*if (n == 3) {
			EditInfo ei = new EditInfo("PTX", 0, 0, 0);
			ei.textf = new TextField(PTX, 40);  // Set default text + width
			return ei;
		}*/
		if (n == 2)
			return new EditInfo("Port", port, 0, 65535);
	    return super.getEditInfo(n);
	}
    void getInfo(String arr[]) {
        //super.getInfo(arr); // TBD add p ort info
        arr[0] = "index = "+ cb_index;
        arr[1] = "addr: 0x"+ Integer.toHexString(cbAddr);
        arr[2] = "port: " + port;
        arr[3] = "port_index: " + port_index;
	}
    
    public void setEditValue(int n, EditInfo ei) {
        int prev_port_index = port_index;
        super.setEditValue(n, ei);
		/*if (n==3)
		PTX = ei.textf.getText();*/
		if (n == 2)
		    port = (int)ei.value;
		
		if (port > 0) {
			//System.out.println("I2C port Set: " + port);
			port_index = i2cPort(port);
            if (prev_port_index >= 0) {
                unregisterCallback(port_index, cb_index);
                delCb(port_index, cb_index);
            }
            cb_index = loadCb(port_index);
            registerCallback(port_index, cb_index);
            checkaddr = true; // check addr incase it changed !
		} else if (port_index > -1) {
            // delete 
            unregisterCallback(port_index, cb_index);
            delCb(port_index, cb_index);
            port_index = -1;
        }
	}
    
    String dump() {
	    return super.dump() + " " + port;
    }
    String getChipName() { return "TPS1689 efuse"; }
    void setupPins() {
	    sizeX = 3;
	    sizeY = 5;
	    pins = new Pin[2];
	    pins[N_VIN] = new Pin(0, SIDE_W, "IN");
	    pins[N_OUT] = new Pin(0, SIDE_E, "OUT");
        pins[N_OUT].output = true;
	    //pins[N_OUT].output = pins[N_OUT].state = true;
    //    pins[N_ADDR0] = new Pin(1, SIDE_E, "ADDR0");
     //   pins[N_ADDR0].output = true;
     //   pins[N_ADDR1] = new Pin(2, SIDE_E, "ADDR1");
     //   pins[N_ADDR1].output = true;

        if (init) {
            System.out.println("TPS1689 Start Iteration!\n");

            // create a device in C
           
        }
    }
    
    void delete() {
        if (port_index >= 0) {
            delCb(port_index, cb_index);
            unregisterCallback(port_index, cb_index);
        }
        init = true;
        System.out.println("TPS1689 Deleted!\n");
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return (flags & FLAG_RESET) != 0; }
    
    
    
    void stamp() {
        /*
        vInConnect = null;
        boolean addr0 = addr0Connect != null;
        addr0Connect = null;
       
        boolean addr1 = addr1Connect != null;
        addr1Connect = null;
        int targetNode = nodes[N_VIN]; // node of the pin you're inspecting
        int addrNode0 = nodes[N_ADDR0];
        int addrNode1 = nodes[N_ADDR1];
        for (int i = 0; i < sim.elmList.size(); i++) {
            CircuitElm ce = sim.getElm(i);
        
            for (int j = 0; j < ce.getPostCount(); j++) {
                if (ce.getNode(j) == targetNode && ce != this) {
                    vInConnect = ce;
                }
                if (ce.getNode(j) == addrNode0 && ce != this) {
                    addr0Connect = ce;
                }
                if (ce.getNode(j) == addrNode1 && ce != this) {
                    addr1Connect = ce;
                }
                if (vInConnect != null && addr0Connect != null && addr1Connect != null) {
                    break;
                }
            }
        }
        // check for address connect
        if ((addr0 && addr0Connect == null) || 
            (addr1 && addr0Connect == null) || 
            (!addr0 && addr0Connect != null) || 
            (!addr1 && addr1Connect != null)) {
            checkaddr = true;
        }*/
       
        //System.out.println("Stamp called TPS! voltin : " + volts[N_VIN]);
        //voltInCb(cb_index, (int) volts[N_VIN]);
	//sim.stampVoltageSource(0, nodes[N_OUT], pins[N_OUT].voltSource, volts[N_VIN]);
    
    // check for addr ...
    /*
    if (nodes[N_ADDR0] == 0) {
        System.out.println("Pin ADDR0 is connected to ground");
    } else {
        System.out.println("Pin ADDR0 is connected to node " + nodes[N_ADDR0]);
        // Here, you could check voltages and currents to infer more
    }
        */
	// sim.stampVoltageSource(nodes[N_VIN], nodes[N_OUT], pins[N_OUT].voltSource, 0);
    
      //sim.stampVoltageSource(nodes[N_VIN], nodes[N_OUT], pins[N_OUT].voltSource);
     // sim.stampVoltageSource(0, nodes[N_OUT], pins[N_OUT].voltSource);
    
    // sim.stampVoltageSource(0, nodes[N_ADDR0], pins[N_ADDR0].voltSource, 5);
    // sim.stampVoltageSource(0, nodes[N_ADDR1], pins[N_ADDR1].voltSource, 5);
  //  sim.stampVoltageSource(nodes[N_VIN], nodes[N_ADDR0], pins[N_ADDR0].voltSource, 0);
        sim.stampNonLinear(nodes[N_VIN]);
        sim.stampNonLinear(nodes[N_OUT]);
   }
	/* 
    void calculateCurrent() {
		double resistance = 0.01; // simulate a low-resistance pass element
    	double vIn = volts[N_VIN];
    	double vOut = volts[N_OUT];

    	double I = (vIn - vOut) / resistance;

    	pins[N_VIN].current = I;
        System.out.println("Vin current: " + I);
    }*/
    int[][] pmbusAddressTable = {
        // addr1State:    O      G      75     150    267
        /* addr0 O */   {0x40,  0x41,  0x42,  0x43,  0x44},
        /* addr0 G */   {0x45,  0x46,  0x47,  0x48,  0x49},
        /* addr0 75 */  {0x4A,  0x4B,  0x4C,  0x4D,  0x4E},
        /* addr0 150 */ {0x50,  0x51,  0x52,  0x53,  0x54},
        /* addr0 267 */ {0x55,  0x56,  0x57,  0x58,  0x59}
    };

    void startIteration() {      
        
    }
    void doStep() {
      // sim.stampVoltageSource(nodes[N_OUT], 0, pins[N_OUT].voltSource, volts[N_VIN]);
      
      double resistance = out ? 0.01 : 1e9; // 1 Ω when enabled, otherwise 10 MΩ

      // VIN = source, VOUT = drain
      sim.stampResistor(nodes[N_VIN], nodes[N_OUT], resistance);
      
        if (port_index < 0) {
            return;
        }
        
        if (!out) {
            // sim.stampVoltageSource(nodes[N_OUT], 0, pins[N_OUT].voltSource, 0);
            sim.updateVoltageSource(0, nodes[N_OUT], pins[N_OUT].voltSource, 0);
            // sim.updateVoltageSource(0, nodes[N_OUT], pins[N_OUT].voltSource, 0);
        } else {
            sim.updateVoltageSource(nodes[N_VIN], nodes[N_OUT], pins[N_OUT].voltSource, volts[N_VIN]);
            // sim.updateVoltageSource(0, nodes[N_OUT], pins[N_OUT].voltSource,
            // volts[N_VIN]);
        }

        // maybe we encase all this under checkaddr?
        if (addr0Connect!= null) {
            double currAddr0 = addr0Connect.getCurrent();
            // compute resistance 
            if (checkaddr || currAddr0 != prev_Addr0Curr) {
                if (currAddr0 > 0) {
                    int R = (int) Math.round((5.0/currAddr0)/1000);
                    if (R < 75) {
                        addr0State = 1;
                    } else if (R < 150) {
                        addr0State = 2;
                    } else if (R < 267) {
                        addr0State = 3;
                    } else {
                        addr0State = 4;
                    }
                }
                checkaddr = true;
            }
            prev_Addr0Curr = addr0Connect.getCurrent();
        }
        
        
        // addr computation
        if (addr1Connect!= null) {
            double currAddr1 = addr1Connect.getCurrent();
            // compute resistance 
            if (checkaddr || currAddr1 != prev_Addr1Curr) {
                if (currAddr1 > 0) {
                    int R = (int) Math.round((5.0/ currAddr1)/1000);
                    if (R < 75) {
                        addr1State = 1;
                    } else if (R < 150) {
                        addr1State = 2;
                    } else if (R < 267) {
                        addr1State = 3;
                    } else {
                        addr1State = 4;
                    }
                }
               // System.out.println("Addr state1:" + addr1State);
                checkaddr = true;
            }
            prev_Addr1Curr = currAddr1;
        }
        
        if (checkaddr) {
            checkaddr = false;
            int address = pmbusAddressTable[addr0State][addr1State];
            if (address != cbAddr) {
                System.out.println("Addr0 State: " + addr0State);
                System.out.println("Addr1 State: " + addr1State);
                System.out.println("CB Addr updated to 0x"+ Integer.toHexString(address).toUpperCase());
                cbAddr = address;
                updateCbAddr(port_index, cb_index, cbAddr);
            }
        }
        
        boolean update = false;
        double resolution = 10.0;
        // round to two decimals for efficiency
        double currVin = Math.round(volts[N_VIN] * resolution) / resolution;
        double currVout = Math.round(volts[N_OUT] * resolution) / resolution;
        double currVinCurr = 0.0;
        
        if (vInConnect != null) {
            currVinCurr = Math.round(vInConnect.getCurrent() * resolution) / resolution;
        }

        if ((currVin >= 0.0 && prev_Vin != currVin) || 
            (currVout >= 0.0 && prev_Vout != currVout) || 
            (currVinCurr >= 0.0 && prev_VinCurr != currVinCurr)) { // update only positive
            update = true;
        }
        prev_Vin = volts[N_VIN];
        prev_Vout = volts[N_OUT];
        prev_VinCurr = currVinCurr;
        if (update) {
            updateCb(port_index, cb_index, currVin, currVout, currVinCurr);
        }
    }
    public void onOutChanged(boolean newOut) {
        this.out = newOut;
    }
    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 2; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 210; }
}
    
