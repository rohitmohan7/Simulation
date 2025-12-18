import java.awt.*;
import java.util.Base64;
import java.util.StringTokenizer;
import java.util.Vector;
import java.io.*;
import java.nio.*;
import java.nio.channels.*;
import java.util.Base64;

    class LogicInputElm extends SwitchElm {
		
	final int FLAG_TERNARY = 1;
	final int FLAG_NUMERIC = 2;

	final int FLAG_JPULL_UP = 0;
	final int FLAG_JPULL_DOWN = 1;
	final int FLAG_JDISABLE = 2;
	Vector<CircuitElm> pullElems = null; 
	private boolean backend_pos = false; // set by native

	double hiV, loV;
	int port, pin;
	int port_index = -1;
	String PTX = "";
	Polygon arrowPoly;
	
	public native int gpioPort(int portIn);
	public native void registerCallback(int port_index, int pin); // Register self with index
    public native void unregisterCallback(int port_index, int pin); // Register self with index
	private int pull = 0; // Field to be set from native
	private boolean check_pull = false;
	public LogicInputElm(int xx, int yy) {
	    super(xx, yy, false);
	    hiV = 5;
	    loV = 0;
		port = 0;
		pin = 0;
	    flags = 2; // hausen: default to numeric
	}
	
	/*static {
		// System.load("C:\\Users\\rohitm\\Downloads\\tps1689.dll"); // Load DLL only
		// once
		System.loadLibrary("gpio");
	}*/
	
	// Inside the class:
	static String base64Decode(String s) {
    try {
        return new String(Base64.getDecoder().decode(s), "UTF-8");
    } catch (Exception e) {
        return "";
    }
	}

	void delete() {
		if (port_index > -1) {
			unregisterCallback(port_index, pin);
		}
	}

	public LogicInputElm(int xa, int ya, int xb, int yb, int f,
			     StringTokenizer st) {
	    super(xa, ya, xb, yb, f, st);
	    try {
		hiV = new Double(st.nextToken()).doubleValue();
		loV = new Double(st.nextToken()).doubleValue();
		//if (st.hasMoreTokens()) {
       // 	PTX = base64Decode(st.nextToken());
    	//}
		pin = new Integer(st.nextToken()).intValue();
		port = new Integer(st.nextToken()).intValue();
	    } catch (Exception e) {
		hiV = 5;
		loV = 0;
		port = 0; // port should map to QEMU GPIO chardev port!
		pin = 0;
	    }
		if (port > 0) {
			//System.out.println("port Set: " + port);
			port_index = gpioPort(port);
			registerCallback(port_index, pin);
		}

	    if (isTernary())
		posCount = 3;
	}
	boolean isTernary() { return (flags & FLAG_TERNARY) != 0; }
	boolean isNumeric() { return (flags & (FLAG_TERNARY|FLAG_NUMERIC)) != 0; }
	int getDumpType() { return 'L'; }
	static String base64Encode(String s) {
    try {
        return Base64.getEncoder().encodeToString(s.getBytes("UTF-8"));
    } catch (Exception e) {
        return "";
    }
}
	String dump() {
	    return super.dump() + " " + hiV + " " + loV + " " + pin + " " + port; 
        //base64Encode(PTX);
	}
	int getPostCount() { return 1; }
	void setPoints() {
	    super.setPoints();
	    lead1 = interpPoint(point1, point2, 1-12/dn);
	    arrowPoly = calcArrowReverse(point1, lead1, 8, 8);
	}
	void draw(Graphics g) {
	    Font f = new Font("SansSerif", Font.BOLD, 20);
	    g.setFont(f);
	    g.setColor(needsHighlight() ? selectColor : whiteColor);
	    String s = position == 0 ? "L" : "H";
	    if (isNumeric())
		s = "" + position;
	    setBbox(point1, lead1, 0);
	    drawCenteredText(g, s, x2, y2, true);
	    setVoltageColor(g, volts[0]);
	    drawThickLine(g, point1, lead1);
	    g.fillPolygon(arrowPoly);
	    updateDotCount();
	    drawDots(g, point1, lead1, curcount);
	    drawPosts(g);
	}
	void setCurrent(int vs, double c) { current = -c; }
	void stamp() {
	    double v = (position == 0) ? loV : hiV;
	    if (isTernary())
		v = position * 2.5;
	    sim.stampVoltageSource(0, nodes[0], voltSource, v);
	}
	/*
	void startWatcherThread(String path) {
    	Thread watcher = new Thread(() -> {
    	    int lastVal = -1;
    	    while (true) {
    	        try {
    	            RandomAccessFile file = new RandomAccessFile(path, "r");
    	            byte val = file.readByte();
    	            file.close();
					System.out.println("Shared memory value: " + val);

    	            int intVal = val & 0xFF;
    	            if (intVal != lastVal) {
    	                lastVal = intVal;
    	                pendingPosition = (intVal != 0) ? 1 : 0; // or intVal if numeric input
    	            }

    	            Thread.sleep(10); // Poll every 10ms
    	        } catch (IOException | InterruptedException e) {
    	            System.err.println("Watcher error: " + e.getMessage());
    	            break; // Optionally retry or stop on error
    	        }
    	    }
    	});

    	watcher.setDaemon(true); // Will exit when applet exits
    	watcher.start();
	}*/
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
	public void doStep() {
			if (port_index > -1) {
				if (backend_pos && position == 0) {
					toggle();
					sim.needAnalyze();
				} else if (!backend_pos && position == 1) {
					toggle();
					sim.needAnalyze();
				}
			}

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
    	/*if (!watcherStarted && PTX != null && !PTX.isEmpty()) {
        	startWatcherThread(PTX);
        	watcherStarted = true;
    	}

    	// Apply only when updated
    	if (pendingPosition != -1) {
    	    position = pendingPosition;
    	    pendingPosition = -1; // Reset after applying
    	}*/
	}
	int getVoltageSourceCount() { return 1; }
	double getVoltageDiff() { return volts[0]; }
	void getInfo(String arr[]) {
	    arr[0] = "logic input";
	    arr[1] = (position == 0) ? "low" : "high";
	    if (isNumeric())
		arr[1] = "" + position;
	    arr[1] += " (" + getVoltageText(volts[0]) + ")";
	    arr[2] = "I = " + getCurrentText(getCurrent());
		// Add shared memory path to the info
    	//arr[3] = "PTX: " + PTX;  // Display the shared memory path
		arr[3] = "port: " + port;
		arr[4] = "pin: " + pin;
	}
	boolean hasGroundConnection(int n1) { return true; }
	public EditInfo getEditInfo(int n) {
	    if (n == 0) {
		EditInfo ei = new EditInfo("", 0, 0, 0);
		ei.checkbox = new Checkbox("Momentary Switch", momentary);
		return ei;
	    }
	    if (n == 1)
		return new EditInfo("High Voltage", hiV, 10, -10);
	    if (n == 2)
		return new EditInfo("Low Voltage", loV, 10, -10);
		/*if (n == 3) {
			EditInfo ei = new EditInfo("PTX", 0, 0, 0);
			ei.textf = new TextField(PTX, 40);  // Set default text + width
			return ei;
		}*/
		if (n == 3)
			return new EditInfo("Port", port, 0, 65535);
		if (n == 4)
			return new EditInfo("pin", pin, 0, 31);
	    return null;
	}
	public void setEditValue(int n, EditInfo ei) {
		int prev_port_index = port_index;
		int prev_pin = pin;

	    if (n == 0)
		momentary = ei.checkbox.getState();
	    if (n == 1)
		hiV = ei.value;
	    if (n == 2)
		loV = ei.value;
		/*if (n==3)
		PTX = ei.textf.getText();*/
		if (n == 3)
		port = (int)ei.value;
		if (n==4)
		pin = (int)ei.value;
		
		if (port > 0) {
			// System.out.println("port Set: " + port);
			port_index = gpioPort(port);
					// just incase unregistor prev callback
			if (prev_port_index >= 0) {
				unregisterCallback(prev_port_index, prev_pin);
			}
			registerCallback(port_index, pin);
		} else if (port_index > -1) {
			unregisterCallback(prev_port_index, prev_pin);
			port_index = -1;
		}
	}
	public void setPull(int pull) {
        this.pull = pull;
		this.check_pull = true;
    }

	public void onValChanged(boolean newOut) {
        this.backend_pos = newOut;
    }

	int getShortcut() { return 'i'; }
    }
