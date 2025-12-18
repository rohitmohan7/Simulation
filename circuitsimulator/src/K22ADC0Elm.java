import java.awt.*;
import java.util.StringTokenizer;

class K22ADC0Elm extends ChipElm {
	int port;
	private int portIndex = -1;
	public native int adcPort(int portIn);
    public K22ADC0Elm(int xx, int yy) { super(xx, yy); }
    public K22ADC0Elm(int xa, int ya, int xb, int yb, int f,
		  StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
	 try {
		port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		port = 0; // port should map to QEMU GPIO chardev port!
	    }
        if (port > 0) { // TBD use i2c/spi port for external ADC
            portIndex = adcPort(port);
			registerCallback(portIndex);
        }
    }
	public native void registerCallback(int port_index); // Register self with index
    public native void unregisterCallback(int port_index); // Register self with index
	public native void sendAdcConvert1(int port_index, int val);
	public native void sendAdcConvert2(int port_index, int val);
	
	
	// convert 1
	private int convert1_clock_cycle = 0;
	private boolean convert1 = false;
	private int convert1_channel = 0;
	
	// convert 2
	private int convert2_clock_cycle = 0;
	private boolean convert2 = false;
	private int convert2_channel = 0;
	
	private int convert_clock_max = 4; // short conversion 
	private int adc_resolution=8; // deafult resolution

    String getChipName() { return "ADC"; }
    boolean needsBits() { return true; }
    void setupPins() {
		sizeX = 11;
		sizeY = 13;
/*/
	sizeX = 2;
	sizeY = bits > 2 ? bits : 2;
	pins = new Pin[getPostCount()];
	
	int i;
	for (i = 0; i != bits; i++) {
	    pins[i] = new Pin(bits-1-i, SIDE_E, "D" + i);
	    //pins[i].output = true;
	}
	pins[bits]   = new Pin(0, SIDE_W, "In");
	pins[bits+1] = new Pin(sizeY-1, SIDE_W, "V+");
*/
	pins = new Pin[getPostCount()];
	pins[0] = new Pin(5, SIDE_W, "dp0");
	pins[1] = new Pin(3, SIDE_W, "dp1");
	pins[2] = new Pin(1, SIDE_W, "dp2");
	pins[3] = new Pin(7, SIDE_W, "dp3");
	
	pins[4] = new Pin(3, SIDE_E, "se4");
	pins[5] = new Pin(5, SIDE_N, "se5");
	pins[6] = new Pin(3, SIDE_N, "se6");
	pins[7] = new Pin(1, SIDE_N, "se7");
	
	pins[8] = new Pin(9, SIDE_E, "se8");
	pins[9] = new Pin(8, SIDE_E, "se9");
	
	pins[10] = new Pin(7, SIDE_S, "se10");
	pins[11] = new Pin(9, SIDE_S, "se11");

	pins[12] = new Pin(7, SIDE_E, "se12");
	pins[13] = new Pin(6, SIDE_E, "se13");

	pins[14] = new Pin(5, SIDE_E, "se14");
 	pins[15] = new Pin(4, SIDE_E, "se15");

	pins[16] = new Pin(10, SIDE_W, "se16");
	pins[17] = new Pin(3, SIDE_S, "se17");
	pins[18] = new Pin(5, SIDE_S, "se18");
	
	pins[19] = new Pin(6, SIDE_W, "dm0");
	pins[20] = new Pin(4, SIDE_W, "dm1");

	pins[21] = new Pin(11, SIDE_W, "se21");
	pins[22] = new Pin(9, SIDE_W, "se22");
	pins[23] = new Pin(1, SIDE_S, "se23");
	
	pins[24] = new Pin(2, SIDE_W, "dm2");
	pins[25] = new Pin(8, SIDE_W, "dm3");
	pins[26] = new Pin(11, SIDE_E, "vrefh");
	pins[27] = new Pin(10, SIDE_E, "vrefl");
	/*pins[4] = new Pin(0, SIDE_E, "DM0");
pins[5] = new Pin(1, SIDE_E, "DM1");
pins[6] = new Pin(2, SIDE_E, "DM2");
pins[7] = new Pin(3, SIDE_E, "DM3");*/
	allocNodes();
    }
	
	void getInfo(String arr[]) {
		arr[0] = "port: " + port;
		arr[1] = "bits: " + adc_resolution;
	}
	
    void execute() {
		/*
	int imax = (1<<bits)-1;
	// if we round, the half-flash doesn't work
	double val = imax*volts[bits]/volts[bits+1]; // + .5;
	int ival = (int) val;
	ival = min(imax, max(0, ival));
	int i;
	for (i = 0; i != bits; i++)
	    pins[i].value = ((ival & (1<<i)) != 0);*/
		
		// TODO VrefH and VrefL and differential pins
		double vrefL = volts[27];
		double vrefH = volts[26];
		
		if (convert1) {
			if (convert1_clock_cycle == convert_clock_max) {
				int imax = (1<<adc_resolution) - 1;
				// if we round, the half-flash doesn't work
				double val = imax * ((volts[convert1_channel] - vrefL)/(vrefH - vrefL)); // + .5;
				int ival = (int) val;
				ival = min(imax, max(0, ival));
				
				//System.out.println("Call back with ADC value: " + ival + " channel: " + convert1_channel + " volts: " + volts[convert1_channel] + " imax: " + imax 
				//		+ " resolution: " + adc_resolution);
				convert1_clock_cycle = 0;
				convert1 = false;
				sendAdcConvert1(portIndex, ival);
			} else {
				convert1_clock_cycle = convert1_clock_cycle+1;
			}
		}
		
		if (convert2) {
			if (convert2_clock_cycle == convert_clock_max) {
				int imax = (1 << adc_resolution) - 1;
				// if we round, the half-flash doesn't work
				
				double val = imax * ((volts[convert2_channel] - vrefL) / (vrefH - vrefL)); // + .5;
				int ival = (int) val;
				ival = min(imax, max(0, ival));

				//System.out.println("Call back with ADC value: " + ival + " channel: " + convert2_channel + " volts: "
				//		+ volts[convert2_channel] + " imax: " + imax + " resolution: " + adc_resolution);
				convert2_clock_cycle = 0;
				convert2 = false;
				sendAdcConvert2(portIndex, ival);
			} else {
				convert2_clock_cycle = convert2_clock_cycle + 1;
			}
		}
    }
	
	void doStep() {
		execute();
	}
	
    int getVoltageSourceCount() { return 0; }
    int getPostCount() { return 28; }
    int getDumpType() { return 201; }

	String dump() {
	    return super.dump() + " " + port;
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

	void delete() {
		if (portIndex > -1) {
			unregisterCallback(portIndex);
		}
	}
	
	public void startConvert1(int channel) {
		//System.out.println("**********Converting channel: " + channel);
		this.convert1_channel = channel;
		this.convert1 = true;
		this.convert1_clock_cycle = 0; // abort existing convert
	}
	
	public void startConvert2(int channel) {
		// System.out.println("**********Converting channel: " + channel);
		this.convert2_channel = channel;
		this.convert2 = true;
		this.convert2_clock_cycle = 0; // abort existing convert
	}
	
	public void setResolution(int resolution) {
		this.adc_resolution = resolution;
		System.out.println("**********Setting rosolution : " + adc_resolution);
	}

	public void setEditValue(int n, EditInfo ei) {
        super.setEditValue(n, ei);
		int prev_port_index = portIndex;
		/*if (n==3)
		PTX = ei.textf.getText();*/
		if (n == 2)
		    port = (int)ei.value;
		
		if (port > 0) {
			//System.out.println("I2C port Set: " + port);
			portIndex = adcPort(port);
			if (prev_port_index >= 0) {
				unregisterCallback(prev_port_index);
			}
			registerCallback(portIndex);
		} else if (portIndex > -1) {
			unregisterCallback(prev_port_index);
			portIndex = -1;
		}
	}
}
    
