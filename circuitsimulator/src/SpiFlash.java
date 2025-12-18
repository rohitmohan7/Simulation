import java.awt.*;
import java.util.StringTokenizer;
import java.util.HashMap;
import java.util.Map;

class SpiFlash extends ChipElm {
    // static block runs only once when the class is loaded
   /*  static {
       // System.load("C:\\Users\\rohitm\\Downloads\\tps1689.dll"); // Load DLL only once
       System.loadLibrary("tps1689");
    }*/
    
    //public native void initNative();
    // c calls
    int spi_port;
    int spi_port_index = -1;
    int spi_pcs_index = -1;
    int spi_pcs_ptx_index = -1;
    int spi_pcs_ptx_pin = -1;
    
    
    public native int gpioPort(int portIn);
    
    public native int spiPort(int portIn);
    public native void csHigh(int portIn, int pcsIndex);
    public native void csLow(int portIn, int pcsIndex);
    
    public native int registerDevice(int port_index, int flashtype); // Register self with index
    public native void unregisterDevice(int port_index, int device_index); // Register self with index
    public native void pcsPin(int port_index, int device_index, int ptx, int pin);

    
    final int N_CS = 0;
    final int N_DO = 1;
    final int N_WP = 2;
    final int N_GND = 3;

    // west
    final int N_VCC = 4;
    final int N_HLD_RST = 5;
    final int N_CLK = 6;
    final int N_DI = 7;
    
    final int FLASH_TYPE_W25Q128JV = 0;
    boolean prev_cs_high = false;

    
    //boolean small_grid = false;

    int getDefaultFlags() { return 0; }
    public SpiFlash(int xx, int yy) { super(xx, yy); spi_port = 0; spi_pcs_ptx_index = -1; spi_pcs_ptx_index = -1;
        /*flags |= (sim.smallGridCheckItem.getState()) ? FLAG_SMALL : 0;*/ }
    public SpiFlash(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    try {
		spi_port = new Integer(st.nextToken()).intValue();
        spi_pcs_ptx_index = new Integer(st.nextToken()).intValue();
        spi_pcs_ptx_pin = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
            System.err.println("SPI Flash load Exception");
		    spi_port = 0; // port should map to QEMU GPIO chardev port!
	    }
        if (spi_port > 0) {
            spi_port_index = spiPort(spi_port);
            spi_pcs_index = registerDevice(spi_port_index, FLASH_TYPE_W25Q128JV);
            pcsPin(spi_port_index, spi_pcs_index, spi_pcs_ptx_index, spi_pcs_ptx_pin);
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
            g.drawString("SPI Flash", x + 28, y_t);
        } else {
            int y_t = y;
            g.drawString("SPI Flash", x+65, y_t);
        }   
        
    }
    public EditInfo getEditInfo(int n) {
		if (n == 2)
			return new EditInfo("spi_port", spi_port, 0, 65535);
        if (n == 3) {
            return new EditInfo("spi_mst_pcs_ptx", spi_pcs_ptx_index, -1, 4);
        }
        if (n == 4) {
            return new EditInfo("spi_mst_pcs_pin", spi_pcs_ptx_pin, -1, 31);
        }
	    return super.getEditInfo(n);
	}
    void getInfo(String arr[]) {
        //super.getInfo(arr); // TBD add p ort info
        arr[0] = "spi_port = "+ spi_port;
        arr[1] = "spi_pcs_ptx_index = "+ spi_pcs_ptx_index;
        arr[1] = "spi_mst_pcs_pin = " + spi_pcs_ptx_pin;
	}
    
    public void setEditValue(int n, EditInfo ei) {
        int prev_spi_port_index = spi_port_index;

        super.setEditValue(n, ei);

		if (n == 2)
		    spi_port = (int)ei.value;
        if (n == 3)
            spi_pcs_ptx_index = (int) ei.value;
        if (n == 4) {
            spi_pcs_ptx_pin = (int) ei.value;
        }
		
        if (n == 2) {
            if (spi_port > 0) {
                spi_port_index = spiPort(spi_port);
                // just incase unregistor prev callback
                if (spi_port_index != spi_port) {
                    if (prev_spi_port_index >= 0) {
                        unregisterDevice(prev_spi_port_index, spi_pcs_index);
                    }
                    spi_pcs_index = registerDevice(spi_port_index, FLASH_TYPE_W25Q128JV);
                }
            } else if (spi_port_index > -1) {
                unregisterDevice(prev_spi_port_index, spi_pcs_index);
                spi_port_index = -1;
            }
        }
        if (spi_port_index != -1 && n==4) {
            pcsPin(spi_port_index, spi_pcs_index, spi_pcs_ptx_index, spi_pcs_ptx_pin);
        }
	}
    
    String dump() {
	    return super.dump() + " " + spi_port + " " + spi_pcs_ptx_index  + " " + spi_pcs_ptx_pin;
    }
    String getChipName() { return "SPI Flash"; }
    void setupPins() {
        System.err.println("Flags small: " + (flags & FLAG_SMALL));
	   // sizeX = (flags & FLAG_SMALL) != 0? 5: 4;
	   // sizeY = (flags & FLAG_SMALL) != 0? 5: 4;
        sizeX = 5;
        sizeY = 5;
	    pins = new Pin[8];
	    pins[N_CS] = new Pin(1, SIDE_W, "CS");
	    pins[N_DO] = new Pin(2, SIDE_W, "DO");
        pins[N_WP] = new Pin(3, SIDE_W, "WP");
        pins[N_GND] = new Pin(4, SIDE_W, "G");

        pins[N_VCC] = new Pin(1, SIDE_E, "VC");
        pins[N_HLD_RST] = new Pin(2, SIDE_E, "H/R");
        pins[N_CLK] = new Pin(3, SIDE_E, "CLK");
        pins[N_DI] = new Pin(4, SIDE_E, "DI");
    }
    
    void delete() {
        if (spi_port_index >= 0) {
           unregisterDevice(spi_port_index, spi_pcs_index);
        }
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return false; }
    
    void stamp() {
        sim.stampNonLinear(nodes[N_CS]);
        sim.stampNonLinear(nodes[N_DO]);
        sim.stampNonLinear(nodes[N_WP]);
        sim.stampNonLinear(nodes[N_GND]);
        sim.stampNonLinear(nodes[N_VCC]);
        sim.stampNonLinear(nodes[N_HLD_RST]);
        sim.stampNonLinear(nodes[N_CLK]);
        sim.stampNonLinear(nodes[N_DI]);
    }

    void startIteration() {      
        
    }
    void doStep() {
/*
        if (spi_port_index < 0) {
            return;
        }
        boolean curr_pcs_high = volts[N_CS] > 0;
        if (curr_pcs_high != prev_cs_high) {
            if (curr_pcs_high == true) {
                csHigh(spi_port_index, spi_pcs_index);
            } else {
                csLow(spi_port_index, spi_pcs_index);
            }
            prev_cs_high = curr_pcs_high;
        }
*/
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 8; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 220; }
}
    
