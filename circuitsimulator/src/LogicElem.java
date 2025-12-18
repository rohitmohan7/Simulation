import java.awt.Checkbox;
import java.awt.Font;
import java.awt.Graphics;
import java.awt.Point;
import java.awt.Polygon;
import java.util.StringTokenizer;
import java.util.Vector;

/**
 * LogicElem - combined LogicInput / LogicOutput behavior.
 * Defaults to input mode (output == false). Toggle at runtime via the "Output
 * (drive GPIO)" checkbox
 * or by calling setOutput(true/false) from native code.
 *
 * Fixes: overrides setCurrent(...) and hasGroundConnection(...) so input-mode
 * current direction
 * matches the original LogicInputElm (prevents reversed dot/arrow behavior).
 */
class LogicElem extends SwitchElm {
	// Flags
	final int FLAG_TERNARY = 1;
	final int FLAG_NUMERIC = 2;
	final int FLAG_PULLDOWN = 4;

	final int FLAG_JPULL_UP = 0;
	final int FLAG_JPULL_DOWN = 1;
	final int FLAG_JDISABLE = 2;

	// Input-mode values:
	double hiV = 5.0;
	double loV = 0.0;
	private boolean backend_pos = false; // set by native for input mode

	// Output-mode value:
	double threshold = 3.0;
	String value = "";

	// GPIO / native
	int port = 0;
	int pin = 0;
	int portIndex = -1;

	// Pull injection
	Vector<CircuitElm> pullElems = null;
	private int pull = FLAG_JDISABLE;
	private boolean check_pull = false;

	// Mode selector: false = input (default), true = output
	private boolean output = false;

	// Output-mode state tracking
	boolean state = false;

	// Drawing
	Polygon arrowPoly;

	// Native hooks — implement in your native library
	public native int gpioPort(int portIn);

	public native void sendGpio(int portIndex, int pin, boolean level);

	public native void registerCallback(int portIndex, int pin);

	public native void unregisterCallback(int portIndex, int pin);

	// Constructors
	public LogicElem(int xx, int yy) {
		super(xx, yy, false);
		flags = FLAG_NUMERIC; // default to numeric display like original input
		if (isTernary())
			posCount = 3;
	}

	public LogicElem(int xa, int ya, int xb, int yb, int f, StringTokenizer st) {
		super(xa, ya, xb, yb, f, st);

		// Parse tokens. Support combined format: hiV loV threshold pin port outputInt
		try {
			hiV = Double.parseDouble(st.nextToken());
			loV = Double.parseDouble(st.nextToken());
			threshold = Double.parseDouble(st.nextToken());
			pin = Integer.parseInt(st.nextToken());
			port = Integer.parseInt(st.nextToken());
			output = Integer.parseInt(st.nextToken()) != 0;
		} catch (Exception ex) {
			// fallback to defaults if file is older or parsing fails
			hiV = 5.0;
			loV = 0.0;
			threshold = 3.0;
			port = 0;
			pin = 0;
			output = false;
		}

		if (port > 0) {
			portIndex = gpioPort(port);
			registerCallback(portIndex, pin);
		}

		if (isTernary())
			posCount = 3;
	}

	String dump() {
		// Persist combined format: hiV loV threshold pin port outputInt
		return super.dump() + " " + hiV + " " + loV + " " + threshold + " " + pin + " " + port + " " + (output ? 1 : 0);
	}

	int getDumpType() {
		return 'Y';
	} // pick a unique char id

	int getPostCount() {
		return 1;
	}

	// Mode helpers
	boolean isTernary() {
		return (flags & FLAG_TERNARY) != 0;
	}

	boolean isNumeric() {
		return (flags & (FLAG_TERNARY | FLAG_NUMERIC)) != 0;
	}

	boolean needsPullDown() {
		return (flags & FLAG_PULLDOWN) != 0 && port <= 0;
	}

	// Toggle mode (callable from native or editor)
	public void setOutput(boolean out) {
		if (out) {
			// send
			//this.state = !this.state;
			sendGpio(this.portIndex, this.pin, this.state);
		}
		
		if (this.output != out) {
			this.output = out;
			// maintain posCount for input-mode behavior
			if (!output && isTernary())
				posCount = 3;
			else
				posCount = 2;
			// recompute arrow/poly immediately
			setPoints();
			// change in stamping (voltage source count) requires re-analysis
			sim.needAnalyze();
			this.check_pull = true;
		}
	}

	// Native callback for input mode
	public void onValChanged(boolean newOut) {
		this.backend_pos = newOut;
	}

	public void setPull(int p) {
		System.out.println("setting pull: " + p + " pin: " + pin);
		this.pull = p;
		this.check_pull = true;
	}

	void setPoints() {
		super.setPoints();
		lead1 = interpPoint(point1, point2, 1 - 12 / dn);
		if (output)
			arrowPoly = calcArrow(point1, lead1, 8, 8);
		else
			arrowPoly = calcArrowReverse(point1, lead1, 8, 8);
	}

	void draw(Graphics g) {
		Font f = new Font("SansSerif", Font.BOLD, 20);
		g.setFont(f);

		if (output) {
			g.setColor(lightGrayColor);
			String s;
			if (isTernary()) {
				if (volts[0] > 3.75)
					s = "2";
				else if (volts[0] > 1.25)
					s = "1";
				else
					s = "0";
			} else if (isNumeric()) {
				s = (volts[0] < threshold) ? "0" : "1";
			} else {
				s = (volts[0] < threshold) ? "L" : "H";
			}
			value = s;
			setBbox(point1, lead1, 0);
			drawCenteredText(g, s, x2, y2, true);
			setVoltageColor(g, volts[0]);
			drawThickLine(g, point1, lead1);
			g.fillPolygon(arrowPoly);
			drawPosts(g);
		} else {
			g.setColor(needsHighlight() ? selectColor : whiteColor);
			String s = (position == 0) ? "L" : "H";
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
	}

	void stamp() {
		if (!output) {
			double v = (position == 0) ? loV : hiV;
			if (isTernary())
				v = position * 2.5;
			sim.stampVoltageSource(0, nodes[0], voltSource, v);
		} else {
			// output-mode: nothing to stamp; output driven by circuit voltages
		}
	}

	int getVoltageSourceCount() {
		return output ? 0 : 1;
	}

	double getVoltageDiff() {
		return volts[0];
	}

	void getInfo(String[] arr) {
		if (output) {
			arr[0] = "logic output";
			String s = (volts[0] < threshold) ? "low" : "high";
			if (isNumeric())
				s = (value == null || value.length() == 0) ? ((volts[0] < threshold) ? "0" : "1") : value;
			arr[1] = s;
			arr[2] = "V = " + getVoltageText(volts[0]);
			arr[3] = "port: " + port;
			arr[4] = "pin: " + pin;
		} else {
			arr[0] = "logic input";
			String s = (position == 0) ? "low" : "high";
			if (isNumeric())
				s = "" + position;
			arr[1] = s + " (" + getVoltageText(volts[0]) + ")";
			arr[2] = "I = " + getCurrentText(getCurrent());
			arr[3] = "port: " + port;
			arr[4] = "pin: " + pin;
		}
	}

	void delete() {
		if (portIndex > -1) {
			unregisterCallback(portIndex, pin);
		}
	}

	public void doStep() {
		if (check_pull) {
			if (pullElems != null) {
				for (CircuitElm ce : pullElems) {
					ce.delete();
					sim.elmList.remove(ce);
				}
				sim.needAnalyze();
			}
			
			if (output) {
				switch (pull) {
					case FLAG_JPULL_UP: {
						Point p3 = computeOffsetPoint(x, y, x2, y2, 48);
						Point p4 = computeOffsetPoint(p3.x, p3.y, x, y, 32);
						String text = "r " + x + " " + y + " " + p3.x + " " + p3.y + " 0 100.0\n" +
								"R " + p3.x + " " + p3.y + " " + p4.x + " " + p4.y + " 0 0 40.0 3.3 0.0 0.0 0.5\n";
						pullElems = new Vector<>();
						sim.readSetup(text, true, pullElems);
					}
						break;
					case FLAG_JPULL_DOWN: {
						Point p3 = computeOffsetPoint(x, y, x2, y2, 48);
						Point p4 = computeOffsetPoint(p3.x, p3.y, x, y, 32);
						String text = "r " + x + " " + y + " " + p3.x + " " + p3.y + " 0 100.0\n" +
								"g " + p3.x + " " + p3.y + " " + p4.x + " " + p4.y + " 0\n";
						pullElems = new Vector<>();
						sim.readSetup(text, true, pullElems);
					}
						break;
					default:
						break;
				}
			}
			check_pull = false;
		}

		if (output) {
			boolean nowHigh = volts[0] > threshold;
			if (nowHigh != state && portIndex > -1) {
				sendGpio(portIndex, pin, nowHigh);
			}
			state = nowHigh;
		} else {
			if (portIndex > -1) {
				if (backend_pos && position == 0) {
					toggle();
					sim.needAnalyze();
				} else if (!backend_pos && position == 1) {
					toggle();
					sim.needAnalyze();
				}
			}
		}
	}

	// ---- CRITICAL FIX: setCurrent and hasGroundConnection ----
	// Ensure input-mode current sign / ground behavior matches original
	// LogicInputElm.
	public void setCurrent(int vs, double c) {
		if (!output) {
			// match original LogicInputElm: invert sign for display and dot logic
			current = -c;
		} else {
			// in output mode, defer to parent's default behavior if available
			try {
				super.setCurrent(vs, c);
			} catch (AbstractMethodError e) {
				// If super doesn't implement setCurrent, fallback to storing same sign
				current = c;
			}
		}
	}

	public boolean hasGroundConnection(int n1) {
		// original LogicInputElm returned true; allow ground connection only in input
		// mode
		return !output;
	}

	// getEditInfo / setEditValue expose ALL fields; index 7 is Output-mode checkbox
	// Index map:
	// 0 - Momentary Switch (checkbox)
	// 1 - High Voltage (double)
	// 2 - Low Voltage (double)
	// 3 - Threshold (double)
	// 4 - Current Required (checkbox -> FLAG_PULLDOWN)
	// 5 - pin (int)
	// 6 - port (int)
	// 7 - Output Mode (checkbox) <- runtime toggle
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
		if (n == 3)
			return new EditInfo("Threshold", threshold, 10, -10);
		if (n == 4) {
			EditInfo ei = new EditInfo("", 0, -1, -1);
			ei.checkbox = new Checkbox("Current Required", (flags & FLAG_PULLDOWN) != 0);
			return ei;
		}
		if (n == 5)
			return new EditInfo("pin", (double) pin, 0, 31);
		if (n == 6)
			return new EditInfo("Port", (double) port, 0, 65535);
	//if (n == 7) {
	//	EditInfo ei = new EditInfo("", 0, -1, -1);
	//	ei.checkbox = new Checkbox("Output (drive GPIO)", output);
	//	return ei;
	//}
		return null;
	}

	public void setEditValue(int n, EditInfo ei) {
		int prevPortIndex = portIndex;
		int prevPin = pin;

		if (n == 0)
			momentary = ei.checkbox.getState();
		if (n == 1)
			hiV = ei.value;
		if (n == 2)
			loV = ei.value;
		if (n == 3)
			threshold = ei.value;
		if (n == 4) {
			if (ei.checkbox.getState())
				flags |= FLAG_PULLDOWN;
			else
				flags &= ~FLAG_PULLDOWN;
		}
		if (n == 5)
			pin = (int) ei.value;
		if (n == 6)
			port = (int) ei.value;
	//if (n == 7) {
	//	boolean newOut = ei.checkbox.getState();
	//	setOutput(newOut); // handles posCount and sim.needAnalyze
	//}

		// (re)register callbacks if port changed or first time
		if (port > 0) {
			portIndex = gpioPort(port);
			if (prevPortIndex >= 0 && (prevPortIndex != portIndex || prevPin != pin)) {
				unregisterCallback(prevPortIndex, prevPin);
				registerCallback(portIndex, pin);
			}
		} else if (portIndex > -1) {
			unregisterCallback(prevPortIndex, prevPin);
			portIndex = -1;
		}

		// ensure analysis after edit
		sim.needAnalyze();
	}

	public static Point computeOffsetPoint(double x1, double y1, double x2, double y2, double length) {
		double dx = x2 - x1;
		double dy = y2 - y1;
		double len = Math.sqrt(dx * dx + dy * dy);
		if (len == 0.0)
			throw new IllegalArgumentException("Points must not be the same");
		double offsetX = dy / len * length;
		double offsetY = -dx / len * length;
		double x3 = x1 + offsetX;
		double y3 = y1 + offsetY;
		return new Point((int) Math.round(x3), (int) Math.round(y3));
	}

	int getShortcut() {
		return 'y';
	}
}
