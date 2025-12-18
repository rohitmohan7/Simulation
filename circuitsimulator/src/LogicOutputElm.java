import java.awt.*;
import java.text.BreakIterator;
import java.util.StringTokenizer;
import java.util.Vector;

    class LogicOutputElm extends CircuitElm {
	final int FLAG_TERNARY = 1;
	final int FLAG_NUMERIC = 2;
	final int FLAG_PULLDOWN = 4;

	final int FLAG_JPULL_UP = 0;
	final int FLAG_JPULL_DOWN = 1;
	final int FLAG_JDISABLE = 2;
	Vector<CircuitElm> pullElems = null; 

	double threshold;
	String value;
	Polygon arrowPoly;
	int port, pin;
	boolean state = false;
 	private int portIndex = -1;
	private int pull = 0; // Field to be set from native
	private boolean check_pull = false;
	
	public native int gpioPort(int portIn);
	public native void sendGpio(int port_index, int pin, boolean val);

	public native void registerCallback(int port_index, int pin); // Register self with index
    public native void unregisterCallback(int port_index, int pin); // Register self with index
	
	public LogicOutputElm(int xx, int yy) {
	    super(xx, yy);
	    threshold = 3; // hausen: default to 3
	    flags = 6; // hausen: default to numeric and pulldown
		port = 0;
		pin = 0;
	}
	public LogicOutputElm(int xa, int ya, int xb, int yb, int f,
			      StringTokenizer st) {
	    super(xa, ya, xb, yb, f);
	    try {
		threshold = new Double(st.nextToken()).doubleValue();
		pin = new Integer(st.nextToken()).intValue();
		port = new Integer(st.nextToken()).intValue();
		
	    } catch (Exception e) {
		threshold = 3;
		port = 0; // port should map to QEMU GPIO chardev port!
		pin = 0;
	    }

		if (port > 0) {
			// System.out.println("port Set: " + port);
			portIndex = gpioPort(port);
			registerCallback(portIndex, pin);
		}
	}
	String dump() {
	    return super.dump() + " " + threshold + " " + pin + " " + port;
	}
	int getDumpType() { return 'M'; }
	int getPostCount() { return 1; }
	boolean isTernary() { return (flags & FLAG_TERNARY) != 0; }
	//boolean isNumeric() { return (flags & (FLAG_TERNARY|FLAG_NUMERIC)) != 0; }
	boolean isNumeric() { return true; } // hausen: always numeric
	boolean needsPullDown() { return (flags & FLAG_PULLDOWN) != 0 && port <=0; }

	void setPoints() {
	    super.setPoints();
	    lead1 = interpPoint(point1, point2, 1-12/dn);
	    arrowPoly = calcArrow(point1, lead1, 8, 8);
	}
	void draw(Graphics g) {
	    Font f = new Font("SansSerif", Font.BOLD, 20);
	    g.setFont(f);
	    //g.setColor(needsHighlight() ? selectColor : lightGrayColor);
	    g.setColor(lightGrayColor);
	    String s = (volts[0] < threshold) ? "L" : "H";
	    if (isTernary()) {
		if (volts[0] > 3.75)
		    s = "2";
		else if (volts[0] > 1.25)
		    s = "1";
		else
		    s = "0";
	    } else if (isNumeric())
		s = (volts[0] < threshold) ? "0" : "1";
	    value = s;
	    setBbox(point1, lead1, 0);
	    drawCenteredText(g, s, x2, y2, true);
	    setVoltageColor(g, volts[0]);
	    drawThickLine(g, point1, lead1);
	    g.fillPolygon(arrowPoly);
	    drawPosts(g);
	}
	void stamp() {
	    if (needsPullDown()) {
		    //sim.stampResistor(nodes[0], 0, 1e6);
		}
	}
	double getVoltageDiff() { return volts[0]; }
	void getInfo(String arr[]) {
	    arr[0] = "logic output";
	    arr[1] = (volts[0] < threshold) ? "low" : "high";
	    if (isNumeric())
		arr[1] = value;
	    arr[2] = "V = " + getVoltageText(volts[0]);
		arr[3] = "port: " + port;
		arr[4] = "pin: " + pin;
	}
	public EditInfo getEditInfo(int n) {
	    if (n == 0)
		return new EditInfo("Threshold", threshold, 10, -10);
	    if (n == 1) {
		EditInfo ei = new EditInfo("", 0, -1, -1);
		ei.checkbox = new Checkbox("Current Required", needsPullDown());
		return ei;
	    }
		if (n == 3)
			return new EditInfo("Port", port, 0, 65535);
		if (n == 2)
			return new EditInfo("pin", pin, 0, 31);
	    return null;
	}
	
	public void doStep() {

		/*if (sim != null && resistor_added == false) {
			resistor_added = true;
        	CircuitElm resistor = new ResistorElm(point1.x, point1.y);
        	sim.elmList.addElement(resistor);
        	//sim.needAnalyze(); // reanalyze circuit to add new 
			//sim.cv.repaint();
			//System.out.println("Resistor element created!");
    	}*/
		if (check_pull) {
			if (pullElems != null) { // delete all old elems just in case 
				for (CircuitElm ce : pullElems) {
    				ce.delete();              // Step 1: cleanup
    				sim.elmList.remove(ce);       // Step 2: remove from main list
				}
				sim.needAnalyze();
			}

			switch (pull) {
				case FLAG_JPULL_UP:
				{
					
					// compute offset for resistor
					Point p3 = computeOffsetPoint(x, y, x2, y2, 48);
			
					Point p4 = computeOffsetPoint(p3.x, p3.y, x, y, 32);

    				String text = "r " + x + " " + y + " " + p3.x + " " + p3.y + " 0 100.0\nR " + p3.x + " " + p3.y + " " + p4.x + " " + p4.y +" 0 0 40.0 3.3 0.0 0.0 0.5\n";
					pullElems = new Vector<>();
					sim.readSetup(text, true, pullElems);
				}
				break;
				case FLAG_JPULL_DOWN:
					// compute offset for resistor
					Point p3 = computeOffsetPoint(x, y, x2, y2, 48);
			
					Point p4 = computeOffsetPoint(p3.x, p3.y, x, y, 32);

    				String text = "r " + x + " " + y + " " + p3.x + " " + p3.y + " 0 100.0\ng " + p3.x + " " + p3.y + " " + p4.x + " " + p4.y + " 0\n";
					
					pullElems = new Vector<>();
					sim.readSetup(text, true, pullElems);
					break;
				default:
					break; // do nothing 
			}

			check_pull = false;
		}
		

		boolean curState = (volts[0] > threshold);
		
		if (curState != state) {
			if (portIndex > -1) {
				sendGpio(portIndex, pin, curState);
			}
		}
		state = curState;
	}

	public static Point computeOffsetPoint(double x1, double y1, double x2, double y2, double length) {
    	double dx = x2 - x1;
    	double dy = y2 - y1;
    	double len = Math.sqrt(dx * dx + dy * dy);

    	if (len == 0) {
    	    throw new IllegalArgumentException("Points must not be the same");
    	}

    	// Rotate direction vector 90 degrees clockwise: (dy, -dx)
    	double offsetX = dy / len * length;
    	double offsetY = -dx / len * length;

    	// Apply offset to original point
    	double x3 = x1 + offsetX;
    	double y3 = y1 + offsetY;

    	return new Point((int) Math.round(x3), (int) Math.round(y3));
	}

	void delete() {
		if (portIndex > -1) {
			unregisterCallback(portIndex, pin);
		}
	}
	public void setEditValue(int n, EditInfo ei) {
		int prev_port_index = portIndex;
		int prev_pin = pin;

	    if (n == 0)
		threshold = ei.value;
	    if (n == 1) {
		if (ei.checkbox.getState())
		    flags = FLAG_PULLDOWN;
		else
		    flags &= ~FLAG_PULLDOWN;
	    }
		if (n == 2) // set pin first 
			pin = (int) ei.value;
		if (n == 3)
			port = (int) ei.value;

			
		if (port > 0) {
			 System.out.println("port Set: " + port + " pin: " + pin);
			portIndex = gpioPort(port);
					// just incase unregistor prev callback
			if (prev_port_index >= 0) {
				unregisterCallback(prev_port_index, prev_pin);
			}
			registerCallback(portIndex, pin);
		} else if (portIndex > -1) {
			unregisterCallback(prev_port_index, prev_pin);
			portIndex = -1;
		}
	}

	public void setPull(int pull) {
        this.pull = pull;
		this.check_pull = true;
    }
	int getShortcut() { return 'o'; }
    }
