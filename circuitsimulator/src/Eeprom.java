import java.awt.*;
import java.util.StringTokenizer;

class Eeprom extends ChipElm {
    // static block runs only once when the class is loaded
   /*  static {
       // System.load("C:\\Users\\rohitm\\Downloads\\tps1689.dll"); // Load DLL only once
       System.loadLibrary("tps1689");
    }*/
    
    //public native void initNative();
    // c calls
    int port;
    public native int i2cPort(int portIn);
   
    int port_index = -1;
    int dev_index = -1;
    
    public native void registerCallback(int port_index); // Register self with index
    public native void unregisterCallback(int port_index); // Register self with index
    
    public native int load(int port_index);
    public native void del(int port_index, int index);
    
    public native void setAddr(int port_index, int index, int addr);
    
    static boolean init  = false;
    private int addr=0x50; // default address
    
    final int FLAG_RESET = 2;
    final int N_A0 = 0;
    final int N_A1 = 1;
    static final int N_A2 = 2;
    static final int N_WP = 3;

    int getDefaultFlags() { return FLAG_RESET; }
    public Eeprom(int xx, int yy) { super(xx, yy); port = 0; }
    public Eeprom(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    try {
		port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		port = 0; // port should map to QEMU GPIO chardev port!
	    }
        if (port > 0) {
            port_index = i2cPort(port);
            dev_index = load(port_index);
           // registerCallback(port_index);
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
        arr[0] = "port: " + port;
        arr[1] = "bus_index: " + port_index;
        arr[2] = "dev_index: " + dev_index;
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
                del(port_index, dev_index);
            }
            dev_index = load(port_index);
            addr = 0x50;
		} else if (port_index > -1) {
            // delete 
            del(port_index, dev_index);
            port_index = -1;
        }
	}
    
    String dump() {
	    return super.dump() + " " + port;
    }
    String getChipName() { return "TPS1689 efuse"; }
    void setupPins() {
	    sizeX = 4;
	    sizeY = 2;
	    pins = new Pin[4];
	    pins[N_A0] = new Pin(0, SIDE_N, "A0");
	    pins[N_A1] = new Pin(1, SIDE_N, "A1");
        pins[N_A2] = new Pin(2, SIDE_N, "A2");
        pins[N_WP] = new Pin(3, SIDE_N, "WP");
    }
    
    void delete() {
        if (port_index >= 0) {
            del(port_index, dev_index);
        }
        port_index = -1;
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return (flags & FLAG_RESET) != 0; }
    
    
    
    void stamp() {   
     sim.stampNonLinear(nodes[N_A0]);
     sim.stampNonLinear(nodes[N_A1]);
     sim.stampNonLinear(nodes[N_A2]);
     sim.stampNonLinear(nodes[N_WP]);
    }
	

    void startIteration() {      
        
    }
    void doStep() {
        
        // TODO write protection ?
        if (port_index < 0) {
            return;
        }
        
        int dynamicAddress = 0x50 | (((volts[N_A2] > 2.0) ? 1 : 0) << 2) | (((volts[N_A1] > 2.0)? 1: 0) << 1) | ((volts[N_A0] > 2.0)? 1:0);
        if (dynamicAddress != addr) {
            addr = dynamicAddress;
            //System.out.println("EEPROM I²C address set to 0x" + Integer.toHexString(addr));
            setAddr(port_index, dev_index, addr);
        }
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 4; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 203; }
}
    
