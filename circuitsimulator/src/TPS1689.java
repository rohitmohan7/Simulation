import java.awt.*;
import java.util.StringTokenizer;

class Tps1689 extends ChipElm {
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
    public native boolean uVltFlt(int port_index, int index);
    public native boolean uVltWrnOut(int port_index, int index);
    public native boolean uVltWrn(int port_index, int index);
    public native boolean oVltWrn(int port_index, int index);
    public native boolean oVltFlt(int port_index, int index);
    public native void setOcDet(int port_index, int index);
    public native void setFetOn(int port_index, int index, boolean fetOn);
    public native boolean pgAsrt(int port_index, int index, boolean asrt);
    public native boolean swnDsrt(int port_index, int index);
    public native boolean setOcFlt(int port_index, int index);
    public native boolean setScFlt(int port_index, int index);
   
    int port_index = -1;
    private int cb_index;
    private double prev_Vin = 0.0;
    private double prev_Vout = 0.0;
    private double prev_VinCurr = 0.0;
    int addr_timer = 0;
    
    private CircuitElm vInConnect = null;
    private CircuitElm vOutConnect = null;
    
    private int addr0State = 0;
    private int addr1State = 0;
    
    private boolean out = true; // Field to be set from native
    
   // public native void registerCallback(int port_index, int cbIndex); // Register self with index
   // public native void unregisterCallback(int port_index, int cbIndex); // Register self with index
    
    static boolean init  = false;
    private int cbAddr=0x40; // default address
    
    final int FLAG_RESET = 2;
    final int N_VIN = 0;
    final int N_OUT = 1;
    static final int N_ADDR0 = 2;
    static final int N_ADDR1 = 3;
    static final int N_PGOOD = 4;
    static final int N_FLT = 5;
    static final int N_GND = 6;
    static final int N_SWEN = 7;
    static final int N_DVDT = 8;
    static final int N_SCL = 9;
    static final int N_SDA = 10;
    static final int N_VDD = 11;
    static final int N_EN_UVLO = 12;
    static final int N_ILIM = 13;
    static final int N_IMON = 14;
    static final int N_IREF = 15;
    
    static final double GIMON = 18.23e-6; // µA/A
    static final double GILIM = 18.24e-6; // µA/A
    
    // internal values for overvoltage
    double Vovpr = 60.1; //TBD set from register
    double VovpHist = 3.0;
    double Vovpf = Vovpr - VovpHist;
    boolean overVoltage = false;
    double tOVP = 0.0;
    double vOvprWrn; // todo set 
    boolean overVoltageWrn = false;
    boolean overVoltageFlt = false;

    // values for undervoltage
    boolean UVP = true;
    boolean UVPWarn = false;
    boolean UVPFlt = false;
    double Vuvlorvin = 48.7; //set by VIN_UV_FLT pm bus command default 0x007f, but actual data sheet says 0x008D/54V ?
    double Vuvlofvin = Vuvlorvin-1.6;
    double VuvloVinWrn = 0.0; //TBD
    double vOutUvWarn; // TBD
    boolean bVOutUvWarn = false; // latched
    
    double Vuvpr = 8.5; // VDD thresholds
    double Vuvpf = 7.05;
    
    double Vuvlor = 1.2; // EN/UVLO
    double Vuvlof = 1.106;
    
    double Insdly = 560000; // 560 ms INS_DLY NVM register
    double tInsdly = 0.0;
    
    double Vsdr = 0.51;
    double Vsdf = 0.46;
    
    double tQOD = 0.0;
    // values for undervoltage END
    
    // PG assertion deassertion
    /*
     * After power up, PG is pulled low initially
     */
    boolean pgoodAsserted = false;
    double tPG = 0.0;
    
    //6.3.4.2 Steady-State Overcurrent Protection (Circuit-Breaker)
    double tOC_TIMER = 0.0;
    double OC_TIMER = 3200; // default 3.2 milliseconds TBD set from register ...
    boolean stead_state_oc = false;
    boolean oc_det = false;

    double Id_Startup = 0.47;
    boolean startup = true;

    // SWEN
    boolean prev_swen = false;
    double tSU_TMR = 0.0;
    double SU_TMR = 8000000; // 8 seconds 

    // Fast trip
    double SFT_scale = 2;
    double IFFT = 87.27; // 87.27 Amps
    boolean fastTrip = false;
    boolean scRetry = false; // default off DEVICE_CONFIG[13]
    
    double VOUT_PGTH = 46.0; // default 46 V/0x93
    
    double IDVDT = 2.1e-6; // default 2.1 uA

    public double vIref = 1; // TBD set from register to pin and get from pin

    /*
     * temp
     */
    public double otWarn;
    boolean bOtWarn = false; // TODO TMP

    boolean fltbSMBA = false;

    int getDefaultFlags() { return FLAG_RESET; }
    public Tps1689(int xx, int yy) { super(xx, yy); port = 0; }
    public Tps1689(int xa, int ya, int xb, int yb, int f,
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
        }
    }
    public EditInfo getEditInfo(int n) {
		if (n == 2)
			return new EditInfo("Port", port, 0, 65535);
	    return super.getEditInfo(n);
	}
    void getInfo(String arr[]) {
        //super.getInfo(arr); // TBD add p ort info
        arr[0] = "device_ix = "+ cb_index;
        arr[1] = "addr: 0x"+ Integer.toHexString(cbAddr);
        arr[2] = "port: " + port;
        arr[3] = "i2c_bus_ix: " + port_index;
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
                delCb(port_index, cb_index);
            }
            cb_index = loadCb(port_index);
            cbAddr = 0x40;
            addr_timer = 0;
		} else if (port_index > -1) {
            // delete 
            delCb(port_index, cb_index);
            port_index = -1;
        }
	}
    
    String dump() {
	    return super.dump() + " " + port;
    }
    String getChipName() { return "TPS1689 efuse"; }
    void setupPins() {
	    sizeX = 5;
	    sizeY = 8;
	    pins = new Pin[16];
	    pins[N_VIN] = new Pin(3, SIDE_W, "IN");
	    pins[N_OUT] = new Pin(2, SIDE_W, "OUT");
        pins[N_OUT].output = true;
        pins[N_SDA] = new Pin(1, SIDE_W, "SDA");
        pins[N_SCL] = new Pin(0, SIDE_W, "SCL");
        
	    //pins[N_OUT].output = pins[N_OUT].state = true;
        pins[N_ADDR0] = new Pin(0, SIDE_E, "ADDR0");
        pins[N_ADDR0].output = true;
        pins[N_ADDR1] = new Pin(2, SIDE_E, "ADDR1");
        pins[N_ADDR1].output = true;
        
        pins[N_PGOOD] = new Pin(4, SIDE_E, "PG");
        //pins[N_PGOOD].output = true;
        pins[N_FLT] = new Pin(3, SIDE_E, "FLT");
        pins[N_GND] = new Pin(0, SIDE_S, "GND");
        pins[N_DVDT] = new Pin(4, SIDE_S, "DVDT");
        
        pins[N_VDD] = new Pin(4, SIDE_W, "VDD");
        pins[N_EN_UVLO] = new Pin(5, SIDE_W, "EN");
        
        pins[N_SWEN] = new Pin(6, SIDE_W, "SWEN");
        
        pins[N_ILIM] = new Pin(2, SIDE_S, "ILIM");
        //pins[N_FLT].output = true;
        pins[N_IMON] = new Pin(5, SIDE_E, "IMON");
        pins[N_IREF] = new Pin(6, SIDE_E, "IREF");

        if (init) {
            System.out.println("TPS1689 Start Iteration!\n");

            // create a device in C
           
        }
    }
    
    void delete() {
        if (port_index >= 0) {
            delCb(port_index, cb_index);
        }
        port_index = -1;
        init = true;
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return (flags & FLAG_RESET) != 0; }
    
    boolean prev_steady = false;
    
    void stamp() {
        vInConnect = null;
        int targetNode = nodes[N_VIN]; // node of the pin you're inspecting
      // addr_timer = 0;

        for (int i = 0; i < sim.elmList.size(); i++) {
            CircuitElm ce = sim.getElm(i);
        
            for (int j = 0; j < ce.getPostCount(); j++) {
                if (ce.getNode(j) == targetNode && ce != this) {
                    vInConnect = ce;
                    break;
                }
            }
        }
        
        targetNode = nodes[N_OUT]; // node of the pin you're inspecting
        // addr_timer = 0;

        for (int i = 0; i < sim.elmList.size(); i++) {
            CircuitElm ce = sim.getElm(i);

            for (int j = 0; j < ce.getPostCount(); j++) {
                if (ce.getNode(j) == targetNode && ce != this) {
                    vOutConnect = ce;
                    break;
                }
            }
        }
       
     sim.stampNonLinear(nodes[N_VIN]);
     sim.stampNonLinear(nodes[N_OUT]);
     sim.stampNonLinear(nodes[N_ADDR0]);
     sim.stampNonLinear(nodes[N_ADDR1]);
     sim.stampNonLinear(nodes[N_PGOOD]);
     sim.stampNonLinear(nodes[N_FLT]);
     sim.stampNonLinear(nodes[N_GND]);
     sim.stampNonLinear(nodes[N_DVDT]);
     sim.stampNonLinear(nodes[N_SWEN]);
     sim.stampNonLinear(nodes[N_IMON]);
     sim.stampNonLinear(nodes[N_ILIM]);
     sim.stampNonLinear(nodes[N_IREF]);
     
     sim.stampResistor(nodes[N_VIN], nodes[N_ADDR0], 1000000);
     sim.stampResistor(nodes[N_VIN], nodes[N_ADDR1], 1000000);
     sim.stampResistor(nodes[N_DVDT], nodes[N_GND], 1.9415e6);
    }
	
    int[][] pmbusAddressTable = {
        // addr1State:    O      G      75     150    267
        /* addr0 O */   {0x40,  0x41,  0x42,  0x43,  0x44},
        /* addr0 G */   {0x45,  0x46,  0x47,  0x48,  0x49},
        /* addr0 75 */  {0x4A,  0x4B,  0x4C,  0x4D,  0x4E},
        /* addr0 150 */ {0x50,  0x51,  0x52,  0x53,  0x54},
        /* addr0 267 */ {0x55,  0x56,  0x57,  0x58,  0x59}
    };
    
    double prev_dvdt = 0.0;
    double prev_dvdt_test = 0.0;
    void startIteration() {      
        
    }

    boolean prevFetOn = false;
    void doStep() {
        if (port_index < 0) {
            return;
        }

        boolean curr_swen = Math.abs(volts[N_SWEN]) > 0.3;
        boolean swen_assert = out && !fastTrip && !overVoltage && !stead_state_oc && !UVP;
        boolean FetOn = swen_assert && curr_swen && (tSU_TMR <= SU_TMR); // can remove swen assert ?
        
        //if (FetOn && startup) {
           // sim.stampCurrentSource(nodes[N_VIN], nodes[N_DVDT], 3.15e-6);
        //} else if (volts[N_DVDT] > 0) { // discharge connected cap
        //    sim.stampResistor(nodes[N_DVDT], nodes[N_GND], 490);
        //}

       // if (prev_dvdt != volts[N_DVDT]) {
       //     //System.out.println("New DVDT: " + volts[N_DVDT]);
//
       //      //if (startup) {
       //     double dvdt = (volts[N_DVDT] - prev_dvdt) / (sim.timeStep * 1e3);
       //     if (prev_dvdt_test != dvdt) {
       //         System.out.println("New DVDT slope: " + dvdt);
       //         prev_dvdt_test = dvdt;
       //     }
       //     //}
//
       //     prev_dvdt = volts[N_DVDT];
       // }

        /*
         * Under Voltage
         * he device starts the operation by monitoring the VDD and IN bus
         */
        if (UVP) {
            if (volts[N_VDD] > Vuvpr && volts[N_VIN] > Vuvlorvin) {
                /*
                 * When VDD
                 * & VIN exceed the respective Undervoltage Protection (UVP) thresholds, the
                 * device waits for the insertion delay
                 * timer duration to allow the supply to stabilize before starting up
                 */
                tInsdly += (sim.timeStep * 1e6);
            } else {
                tInsdly = 0.0;
            }
            
            if ( tInsdly > Insdly ) { // sample EV/UVLO
               // System.err.println("TPS1689 tInsdly > Insdly " + volts[N_EN_UVLO]);
                if (volts[N_EN_UVLO] > Vuvlor) { // Device is fully ON
                    System.out.println("TPS1689 Device On! EN: " + volts[N_EN_UVLO] + "  VDD: " + volts[N_VDD] + " VIN: " + volts[N_VIN]);
                    // reset the faults but status bit stays asserted
                    UVP = false;
                    startup = true; // ? check 
                    tSU_TMR = 0.0; // make sure to reset startup timer
                    tInsdly = 0.0;     
                } else {
                    tInsdly = Insdly + 0.01; // wait for EN/UVLO
                }
            }
        } else {

            if (!bVOutUvWarn && volts[N_OUT] < vOutUvWarn) {
                if (uVltWrnOut(port_index, cb_index) == true) {
                    fltbSMBA = true;
                }
                bVOutUvWarn = true;
            }

            if (!UVPWarn && volts[N_VIN] < VuvloVinWrn) {
                UVPWarn = true;
                if (uVltWrn(port_index, cb_index) == true){
                    fltbSMBA = true;
                } // latched
            }

            if (!UVPFlt && volts[N_VIN] < Vuvlofvin) {
                UVPFlt = true;
                if (uVltFlt(port_index, cb_index) == true) // latched
                {
                    fltbSMBA = true;
                }
            }

            if (volts[N_VDD] < Vuvpf || volts[N_VIN] < Vuvlofvin || volts[N_EN_UVLO] < Vuvlof) { // instant shutdown
                swen_assert = FetOn = false;
                //tInsdly += (sim.timeStep * 1e6);
                if ((Vsdf < volts[N_EN_UVLO])  && (volts[N_EN_UVLO] < Vuvlof)) // check for output discharge
                {
                    if (tQOD <= 5900) { // 5.9 milliseconds
                        tQOD += (sim.timeStep * 1e6);
                    }

                    if (tQOD > 5900) {
                        // TBD Output discharge 
                    }
                } else if (Vsdf > volts[N_EN_UVLO]) {
                    // resets latch off 
                    stead_state_oc = false;
                    fastTrip = false;
                    UVP = true;
                    System.out.println("TPS1689 UnderVoltage EN:" +  volts[N_EN_UVLO] + "  VDD: " + volts[N_VDD] + " VIN: " + volts[N_VIN] + "\n");
                }
            }
        }

        // TODO temp
        if (!overVoltageWrn && volts[N_VIN] > vOvprWrn) {
            overVoltageWrn = true; // latch
            if (oVltWrn(port_index, cb_index) == true) {
                fltbSMBA = true;
            }
        }

        if (!overVoltage) {
            // check for overvoltage
            if (volts[N_VIN] > Vovpr) {
                tOVP += (sim.timeStep * 1e6);
            } else {
                tOVP = 0.0; // reset the time
            }

            if (tOVP > 1.5) { // 1.5us
                overVoltage = true;
                if (!overVoltageFlt) {
                    overVoltageFlt = true;
                    if (oVltFlt(port_index, cb_index) == true) {
                        fltbSMBA = true;
                    }
                }
            }
        } else {
            if (volts[N_VIN] < Vovpf) {
                overVoltage = false;
                startup = true; // after over voltage should do dvdt
                tSU_TMR = 0.0;
            } else if (!overVoltageFlt) {
                overVoltageFlt = true;
                if (oVltFlt(port_index, cb_index) == true) {
                    fltbSMBA = true;
                }
            }
        }
        double IOut = Math.abs(vOutConnect != null ? vOutConnect.getCurrent() : 0.0);

        boolean steadyState = false;
       
        // ---- MOSFET parameters (tweak these for your device) ----
        double Vth = 2.0;
        double VgsOnDrive = 10.0; // gate drive amplitude (assumes you can create this above source)
        double k = 2.5;
        double lambda = 0.001;
        double Rds_on_min = 0.001; // 1 mΩ
        double Ileak = 1e-6;

        // read node voltages
        // CORRECT: drain = VIN (supply), source = OUT (load side)
        double Vdrain = volts[N_VIN];
        double Vsource = volts[N_OUT];

        // approximate gate voltage provided by driver
        // This approximates a driver that attempts to make Vgs = VgsOnDrive
        
        double Vgate = FetOn? (Vsource + VgsOnDrive) : Vsource;

        // clamp Vgs to device limits
        double Vgs = Vgate - Vsource;

        // correct sign for Vds: Vd - Vs
        double Vds = Vdrain - Vsource;

        double Id = 0.0;
        if (Vgs <= Vth) {
            // small leakage; direction follows Vds (drain->source positive when Vd>Vs)
            Id = Ileak * Math.signum(Vds);
        } else {
            double Vov = Vgs - Vth;
            if (Vds <= Vov) {
                Id = k * ((Vov * Vds) - 0.5 * Vds * Vds) * (1.0 + lambda * Vds);
                steadyState = true;
            } else {
                // saturation
                Id = 0.5 * k * Vov * Vov * (1.0 + lambda * Vds);
            }

            if (startup && Math.abs(Id) > Id_Startup) { // startup current protection
                Id = Math.signum(Id) * Id_Startup;

                double Vov_eff;
                if (Vds <= Vgs - Vth) {
                    // triode inversion
                    Vov_eff = ( (Id / (k * (1.0 + lambda * Vds))) + 0.5 * Vds * Vds ) / Vds;
                } else {
                    // saturation inversion
                    Vov_eff = Math.sqrt( (2.0 * Id) / (k * (1.0 + lambda * Vds)) );
                }
            
                double Vgs_eff = Vov_eff + Vth;
            
                // optionally force your "effective" gate to correspond
                Vgs = Vgs_eff;
                Vgate = Vsource + Vgs_eff;
            }

            if (Double.isNaN(Id) || Double.isInfinite(Id))
                Id = 0.0;
        }

        // compute equivalent resistance (use magnitudes)
        double absVds = Math.abs(Vds);
        double absId = Math.abs(Id);
        double R;
        if (absVds < 1e-12 || absId < 1e-12) {
            R = (absId > 0.0) ? Math.max(Rds_on_min, absVds / absId) : 1e9;
        } else {
            R = Math.abs(Vds / Id);
            R = Math.max(R, Rds_on_min);
            R = Math.min(R, 1e9);
        }

        sim.stampResistor(nodes[N_VIN], nodes[N_OUT], R);

        // debug print (enable for testing)
        boolean debug = false;
        if (true) {
            if (overVoltage){
                System.out.println("TPS1689 over voltage!");
            } else if (stead_state_oc) {
               // System.out.println("stead_state_oc!");
            } 
            else if (UVP) {
                //System.out.println("under voltage!");
            }
        }

        if (debug && !UVP /*&& volts[N_OUT] < 50.91 && (Math.abs(prev_Vgs - Vgs) > 0.0001)*/) {
            System.out.println(String.format(
                    "VIN=%.3f VOUT=%.3f Vgs=%.3f Vds=%.3f Id=%.3f R=%.6f",
                    volts[N_VIN], volts[N_OUT], Vgs, Vds, Id, R));
        }
        if (Vgs >= VgsOnDrive) {
            startup = false; // turn off startup
            tSU_TMR = 0.0;
        }

        if (startup) {
            if ((curr_swen && !prev_swen) || ((0.0 < tSU_TMR) && (tSU_TMR <= SU_TMR))) {
               // System.out.println("Tps1689 SWEN asserted!");
                tSU_TMR += (sim.timeStep * 1e6);
            }
        }
        if (prev_swen != curr_swen && !curr_swen) { // should there be seperate boolean check ?
            if (swnDsrt(port_index, cb_index) == true) {
                fltbSMBA = true;
            }
        }
        prev_swen = curr_swen;

        double RSwen = swen_assert? 1e9: 0.01;
        
        if (!pgoodAsserted) {
            /*
             * When the FET gate voltage reaches the
             * full overdrive indicating that the inrush sequence is complete and the device
             * is capable of delivering full power,
             * the PG pin is asserted high after a de-glitch time (tPGA)
             */
            if (Vgs >= VgsOnDrive) {
                tPG += (sim.timeStep * 1e6);
            } else {
                tPG = 0.0;
            }
            
            if (tPG > 100.0) { // 100 us
                System.out.println("Tps1689 PG asserted!");
                pgoodAsserted = true;
                pgAsrt(port_index, cb_index, true);
                tPG = 0.0;
            }
        } else {
            /*
             * The PG is de-asserted if the output voltage falls below a threshold at any
             * point during normal operation or the
             * device detects a fault (except short-circuit).
             */
            
            if (Vsource < VOUT_PGTH) {
                tPG += (sim.timeStep * 1e6);
            } else {
                tPG = 0.0;
            }
            
            if (tPG > 3) { // 3 us
                pgoodAsserted = false;
                if (pgAsrt(port_index, cb_index, false) == true){
                    fltbSMBA = true;
                }
                tPG = 0.0;
            }
        }
        
        double RPg = pgoodAsserted? 1e9: 0.01;
        double RFlt = fltbSMBA/*fastTrip || stead_state_oc || (tSU_TMR > SU_TMR)*/? 0.01: 1e9;
        
        sim.stampResistor(nodes[N_GND], nodes[N_FLT], RFlt);
        sim.stampResistor(nodes[N_GND], nodes[N_PGOOD], RPg);
        sim.stampResistor(nodes[N_GND], nodes[N_SWEN], RSwen);
      //  System.out.println(" R addr: " + RAddr0);
      
        //if (volts[N_VIN] > 0 && debug) {
        //    System.out.println("Rimon: " + Rimon_measured + " Iocp: " + Iocp);
        //}
        double iImon = (IOut) * GIMON; 
        sim.stampCurrentSource( nodes[N_VIN], nodes[N_IMON], iImon);

        double Ilim = Id * GILIM;
        sim.stampCurrentSource( nodes[N_VIN], nodes[N_ILIM], Ilim);

        double Riref = 0.01;     // very low output impedance
        sim.stampResistor(nodes[N_IREF], nodes[N_GND], Riref);
        sim.stampCurrentSource(nodes[N_GND], nodes[N_IREF], vIref / Riref);

        double cLrefLin = (1.1 * volts[N_IREF])/3;

        //if (volts[N_ILIM] > cLrefLin){
        //    System.out.println("OCP? :" + IOut);
        //}

        if (/*(IOut > 1) &&*/ prev_steady && FetOn/*!stead_state_oc*/) { //TBD move before FET code
            //double Isft = startup? (SFT_scale * Id_Startup) : (SFT_scale * Iocp); //

            // ceck fast trip
            if (IOut >= IFFT) {
                System.out.println("FFT Fast trip!: " + IOut + "Steady State: " + steadyState + " prev steady: " + prev_steady);
                // tFFT is 200 ns way less than timestep
                fastTrip = true;
                if (setScFlt(port_index, cb_index) == true) {
                    fltbSMBA = true;
                }
            } else if (volts[N_IMON] >= (SFT_scale * volts[N_IREF])) { // TODO startup ?
                System.out.println("TPS1689 SFT Fast trip!: " + IOut + "Steady State: " + steadyState);
                // tFFT is 400 ns way less than timestep
                fastTrip = true;
                if (setScFlt(port_index, cb_index) == true) {
                    fltbSMBA = true;
                }
            } else if (volts[N_IMON] >= volts[N_IREF]) { // should it be >= or > ? and during startup ?
                tOC_TIMER += (sim.timeStep * 1e6);
                if (!oc_det) {
                    setOcDet(port_index, cb_index); // latched
                    oc_det = true;
                }
            } else {
                tOC_TIMER = 0;
            }
            
            if (tOC_TIMER > OC_TIMER) {
                System.out.println("stead_state_oc: "+ IOut);
                stead_state_oc = true;
                if (setOcFlt(port_index, cb_index) == true) {
                    fltbSMBA = true;
                }
            }
        }
        prev_steady = steadyState;

        if (prevFetOn != FetOn) {
            prevFetOn = FetOn;
            setFetOn(port_index, cb_index, FetOn);
        }
        
       //if (port_index < 0) {
       //    return;
       //}
        
        if (addr_timer < 100 && !out) { // for some reason when out is on address changes ... do for some time after
            // stamp ?

            if (addr_timer == 99) // check only on 99th
            {
                int RAddr0 = (int) Math.round(((volts[N_ADDR0] * 1000000) / (volts[N_VIN] - volts[N_ADDR0])));
                int RAddr1 = (int) Math.round(((volts[N_ADDR1] * 1000000) / (volts[N_VIN] - volts[N_ADDR1])));

                int curr_addr0_state = 0;
                int curr_addr1_state = 0;

                if (RAddr0 < 0) { // not connected
                    curr_addr0_state = 0;
                } else if (RAddr0 < 75000) { // ground
                    curr_addr0_state = 1;
                } else if (RAddr0 < 150000) { // 75k to ground
                    curr_addr0_state = 2;
                } else if (RAddr0 < 267000) { // 150k to ground
                    curr_addr0_state = 3;
                } else { // 267k to ground
                    curr_addr0_state = 4;
                }

                if (RAddr1 < 0) { // not connected
                    curr_addr1_state = 0;
                } else if (RAddr1 < 75000) { // ground
                    curr_addr1_state = 1;
                } else if (RAddr1 < 150000) { // 75k to ground
                    curr_addr1_state = 2;
                } else if (RAddr1 < 267000) { // 150k to ground
                    curr_addr1_state = 3;
                } else { // 267k to ground
                    curr_addr1_state = 4;
                }

                if ((curr_addr0_state != addr0State) || (curr_addr1_state != addr1State)) {

                    addr0State = curr_addr0_state;
                    addr1State = curr_addr1_state;
                    int address = pmbusAddressTable[addr0State][addr1State];
                    if (address != cbAddr) {
                        // System.out.println("Addr0 State: " + addr0State);
                        // System.out.println("Addr1 State: " + addr1State);
                        System.out.println("CB Addr updated to 0x" + Integer.toHexString(address).toUpperCase());
                        cbAddr = address;
                        updateCbAddr(port_index, cb_index, cbAddr);
                    }
                }
            }

            addr_timer++;
        }
        
        boolean update = false;
        double resolution = 10.0;
        // round to two decimals for efficiency
        double currVin = Math.round(volts[N_VIN] * resolution) / resolution;
        double currVout = Math.round(volts[N_OUT] * resolution) / resolution;
        double currVinCurr = 0.0;
        
        if (vInConnect != null) { 
            currVinCurr = Math.round(Math.abs(vInConnect.getCurrent()) * resolution) / resolution;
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
        if (newOut && !this.out) {
            // reset latches
            this.stead_state_oc = false;
            this.fastTrip = false;
            this.tSU_TMR = 0.0;
        }

        this.out = newOut;
    }
    public void onClrFlt() {
        this.fltbSMBA = false;
        this.bVOutUvWarn = false;
        this.UVPWarn = false;
        this.UVPFlt = false;
        this.overVoltageFlt = false;
        this.overVoltageWrn = false;
        this.oc_det = false;
    }

    public void onVIrefChanged(double vIrefIn) {
        this.vIref = vIrefIn;
    }

    public void onInsDlyChanged(double insdlyIn) {
        this.Insdly = insdlyIn;
    }

    public void onOtWarnChanged(double otWarnIn) {
        this.otWarn = otWarnIn;
    }
    public void onVInOvFltChanged(double vInOvFlt) {
        this.Vovpr = vInOvFlt;
        this.Vovpf = vInOvFlt - this.VovpHist;
    }

    public void onVInOvWrnChanged(double vInOvWrn) {
        this.vOvprWrn = vInOvWrn;
    }

    public void onVInUvFltChanged(double vInUvFlt) {
        this.Vuvlorvin = vInUvFlt;
        this.Vuvlofvin = vInUvFlt - 1.6;
    }
    public void onVInUvWrnChanged(double vInUvWrn) {
        this.VuvloVinWrn = vInUvWrn;
    }
    public void onVOutPgThChanged(double vOutPgth) {
        this.VOUT_PGTH = vOutPgth;
    }
    public void onOcTimerChanged(double ocTimerIn) {
        this.OC_TIMER = ocTimerIn;
    }
    public void onvOutUvWrnChanged(double vOutUvWarnIn) {
        this.vOutUvWarn = vOutUvWarnIn;
    }
    public void rstCfg (double insdlyIn, 
                        double ocTimerIn, 
                        double vIrefIn,
                        double vInOvFlt,
                        double vInOvWrn,
                        double vInUvFlt,
                        double vInUvWrn,
                        double vOutUvWarnIn,
                        double vOutPgth) {
        this.Insdly = insdlyIn;
        this.OC_TIMER = ocTimerIn;
        this.vIref = vIrefIn;
        this.Vovpr = vInOvFlt;
        this.Vovpf = vInOvFlt - this.VovpHist;
        this.vOvprWrn = vInOvWrn;
        this.Vuvlorvin = vInUvFlt;
        this.Vuvlofvin = vInUvFlt - 1.6;
        this.VuvloVinWrn = vInUvWrn;
        this.vOutUvWarn = vOutUvWarnIn;
        this.VOUT_PGTH = vOutPgth;
    }
    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 16; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 200; }
}
    
