import java.awt.*;
import java.util.StringTokenizer;

class K22_144_LQFP extends ChipElm {
    public K22_144_LQFP(int xx, int yy) { super(xx, yy); }
    public K22_144_LQFP(int xa, int ya, int xb, int yb, int f,
		  StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
	 try {
		//port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		//port = 0; // port should map to QEMU GPIO chardev port!
	    }
    }	

    String getChipName() { return "K22_144_LQFP"; }

    void setupPins() {
		sizeX = 36;
		sizeY = 36;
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
	pins[0] = new Pin(0, SIDE_W, "PTE0");
	pins[1] = new Pin(1, SIDE_W, "PTE1");
	pins[2] = new Pin(2, SIDE_W, "PTE2");
	pins[3] = new Pin(3, SIDE_W, "PTE3");
	
	

	pins[4] = new Pin(4, SIDE_W, "VDD");
	pins[5] = new Pin(5, SIDE_W, "VSS");
	pins[6] = new Pin(6, SIDE_W, "PTE4");
	pins[7] = new Pin(7, SIDE_W, "PTE5");
	
	pins[8] = new Pin(8, SIDE_W, "PTE6");
	pins[9] = new Pin(9, SIDE_W, "PTE7");

	// AD 10 & 11 reserved
	pins[10] = new Pin(10, SIDE_W, "PTE8");
	pins[11] = new Pin(11, SIDE_W, "PTE9");

	pins[12] = new Pin(12, SIDE_W, "PTE10");
 	pins[13] = new Pin(13, SIDE_W, "PTE11");

	pins[14] = new Pin(14, SIDE_W, "PTE12");
	pins[15] = new Pin(15, SIDE_W, "VDD");
	pins[16] = new Pin(16, SIDE_W, "VSS");

	pins[17] = new Pin(17, SIDE_W, "VSS");
	pins[18] = new Pin(18, SIDE_W, "USB0_DP");
	pins[19] = new Pin(19, SIDE_W, "USB0_DM");
	pins[20] = new Pin(20, SIDE_W, "VOUT33");
	pins[21] = new Pin(21, SIDE_W, "VREGIN");
	pins[22] = new Pin(22, SIDE_W, "ADC0_DP1");
	pins[23] = new Pin(23, SIDE_W, "ADC0_DM1");
	pins[24] = new Pin(24, SIDE_W, "ADC1_DP1");
	pins[25] = new Pin(25, SIDE_W, "ADC1_DM1");
	pins[26] = new Pin(26, SIDE_W, "ADC0_DP0/ADC1_DP3");
	pins[27] = new Pin(27, SIDE_W, "ADC0_DM0/ADC1_DM3");
	pins[28] = new Pin(28, SIDE_W, "ADC1_DP0/ADC0_DP3");
	pins[29] = new Pin(29, SIDE_W, "ADC1_DM0/ADC0_DM3");
	pins[30] = new Pin(30, SIDE_W, "VDDA");
	pins[31] = new Pin(31, SIDE_W, "VREFH");
	pins[32] = new Pin(32, SIDE_W, "VREFL");
	pins[33] = new Pin(33, SIDE_W, "VSSA");
	pins[34] = new Pin(34, SIDE_W, "SE16/CMP2_IN2/ADC0_SE22");
	pins[35] = new Pin(35, SIDE_W, "SE16/CMP1_IN2/ADC0_SE21");
	
	/*pins[4] = new Pin(0, SIDE_E, "DM0");
pins[5] = new Pin(1, SIDE_E, "DM1");
pins[6] = new Pin(2, SIDE_E, "DM2");
pins[7] = new Pin(3, SIDE_E, "DM3");*/
	allocNodes();
    }
	
	void getInfo(String arr[]) {
	}
	
    void execute() {
    }
	
	void doStep() {
		execute();
	}
	
    int getVoltageSourceCount() { return 0; }
    int getPostCount() { return 36; }
    int getDumpType() { return 202; }

	String dump() {
	    return super.dump();
	}

	public EditInfo getEditInfo(int n) {
	    return super.getEditInfo(n);
	}

	void delete() {

	}
	
	public void setEditValue(int n, EditInfo ei) {
        super.setEditValue(n, ei);
		/*if (n==3)
		PTX = ei.textf.getText();*/
		
	}
}
    
