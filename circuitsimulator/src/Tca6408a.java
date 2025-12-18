import java.awt.*;
import java.util.StringTokenizer;

class Tca6408a extends ChipElm {

    int port;
    int port_index = -1;
    int dev_index = -1;
    
    // native functions
    public native int i2cPort(int portIn);
    public native int loadDevice(int port_index);
    public native void delDevice(int port_index, int index);
    public native void updateAddr(int port_index, int index, boolean addr);
    public native void updatePortIn(int port_index, int index, int pinStat);
    
    private boolean addr=false; // default address
    
    final int FLAG_RESET = 2;
    final int N_VCCP = 0;
    final int N_P0 = 1;
    static final int N_P1 = 2;
    static final int N_P2 = 3;
    static final int N_P3 = 4;
    static final int N_P4 = 5;
    static final int N_P5 = 6;
    static final int N_P6 = 7;
    static final int N_P7 = 8;
    static final int N_VCCI = 9;
    static final int N_SCL = 10;
    static final int N_SDA = 11;
    static final int N_INT = 12;
    static final int N_RESET = 13;
    static final int N_ADDR = 14;
    static final int N_GND = 15;
    
    int pinStat = 0;

    int getDefaultFlags() { return FLAG_RESET; }
    public Tca6408a(int xx, int yy) { super(xx, yy); port = 0; }
    public Tca6408a(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    try {
		port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		port = 0; // port should map to QEMU GPIO chardev port!
	    }
        if (port > 0) {
            port_index = i2cPort(port);
            dev_index = loadDevice(port_index);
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
                delDevice(port_index, dev_index);
            }
            dev_index = loadDevice(port_index);
            
            // reset incase
            addr = false;
            pinStat = 0;
		} else if (port_index > -1) {
            // delete 
            delDevice(port_index, dev_index);
            port_index = -1;
        }
	}
    
    String dump() {
	    return super.dump() + " " + port;
    }
    String getChipName() { return "TPS1689 efuse"; }
    void setupPins() {
	    sizeX = 4;
	    sizeY = 9;
	    pins = new Pin[16];
	    pins[N_VCCP] = new Pin(0, SIDE_W, "VC");
	    pins[N_P0] = new Pin(1, SIDE_W, "P0");
        pins[N_P1] = new Pin(2, SIDE_W, "P1");
        pins[N_P2] = new Pin(3, SIDE_W, "P2");
        pins[N_P3] = new Pin(4, SIDE_W, "P3");
        pins[N_P4] = new Pin(5, SIDE_W, "P4");
        pins[N_P5] = new Pin(6, SIDE_W, "P5");
        pins[N_P6] = new Pin(7, SIDE_W, "P6");
        pins[N_P7] = new Pin(8, SIDE_W, "P7");
        pins[N_VCCI] = new Pin(0, SIDE_E, "VCI");
        
        pins[N_SCL] = new Pin(2, SIDE_E, "SCL");
        pins[N_SDA] = new Pin(3, SIDE_E, "SDA");
        
        pins[N_INT] = new Pin(5, SIDE_E, "INT");
        pins[N_RESET] = new Pin(6, SIDE_E, "RST");
        
        pins[N_ADDR] = new Pin(7, SIDE_E, "ADR");
        pins[N_GND] = new Pin(8, SIDE_E, "GND");
    }
    
    void delete() {
        if (port_index >= 0) {
            delDevice(port_index, dev_index);
        }
        port_index = -1;
        System.out.println("Eprom Deleted!\n");
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return (flags & FLAG_RESET) != 0; }
    
    
    
    void stamp() {   
     sim.stampNonLinear(nodes[N_VCCP]);
     sim.stampNonLinear(nodes[N_P0]);
     sim.stampNonLinear(nodes[N_P1]);
     sim.stampNonLinear(nodes[N_P2]);
     sim.stampNonLinear(nodes[N_P3]);
     sim.stampNonLinear(nodes[N_P4]);
     sim.stampNonLinear(nodes[N_P5]);
     sim.stampNonLinear(nodes[N_P6]);
     sim.stampNonLinear(nodes[N_P7]);
     sim.stampNonLinear(nodes[N_VCCI]);
     sim.stampNonLinear(nodes[N_SCL]);
     sim.stampNonLinear(nodes[N_SDA]);
     sim.stampNonLinear(nodes[N_INT]);
     sim.stampNonLinear(nodes[N_RESET]);
     sim.stampNonLinear(nodes[N_ADDR]);
     sim.stampNonLinear(nodes[N_GND]);
    }
	

    void startIteration() {      
        
    }
    void doStep() {
        if (port_index < 0) {
            return;
        }
        
        // set addr status
        boolean curr_addr = volts[N_ADDR] > 0;
        
        if (curr_addr != addr) {
            addr = curr_addr;
            updateAddr(port_index, dev_index, addr);
        }
        
        // set port status
        int curr_port_stat = 0;
        for (int pin = 1; pin <= 8; pin++) {
            if (volts[pin] > 0) {
                curr_port_stat |= (1 << (pin -1));
            }
        }
        
        if (curr_port_stat != pinStat) {
            pinStat = curr_port_stat;
            updatePortIn(port_index, dev_index, pinStat);
        }
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 16; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 207; }
}
    
