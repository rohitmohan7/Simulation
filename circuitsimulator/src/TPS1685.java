import java.awt.*;
import java.util.StringTokenizer;

class Tps1685 extends ChipElm {
    // static block runs only once when the class is loaded
   /*  static {
       // System.load("C:\\Users\\rohitm\\Downloads\\Tps1685.dll"); // Load DLL only once
       System.loadLibrary("Tps1685");
    }*/
    
    //public native void initNative();
    // c calls
    
    private CircuitElm vInConnect = null;
    private CircuitElm vOutConnect = null;

    
   // public native void registerCallback(int port_index, int cbIndex); // Register self with index
   // public native void unregisterCallback(int port_index, int cbIndex); // Register self with index
    
    
    final int FLAG_RESET = 2;
    final int N_VIN = 0;
    final int N_OUT = 1;
    static final int N_TEMP = 2;
    static final int N_PGOOD = 3;
    static final int N_FLT = 4;
    static final int N_GND = 5;
    static final int N_SWEN = 6;
    static final int N_DVDT = 7;
    static final int N_MODE = 8;
    static final int N_OVP = 9;
    static final int N_VDD = 10;
    static final int N_EN_UVLO = 11;
    static final int N_ILIM = 12;
    static final int N_IMON = 13;
    static final int N_IREF = 14;
    
    static final double GIMON = 18.23e-6; // µA/A
    static final double GILIM = 18.24e-6; // µA/A
    
    // internal values for overvoltage
    double VovprMax = 1.2;
    double VovpHist = 0.57;
    double VovpfMax = VovprMax - VovpHist;
    double VovprInMax = 95;
    double VovpfInMax = 90;
   // double VovpfMax = Vovpr - VovpHist;
    boolean overVoltage = false;
    double tOVP = 0.0;
    
    
    // values for undervoltage
    boolean UVP = true;
    double Vuprvin = 9; //set by VIN_UV_FLT pm bus command default 0x007f, but actual data sheet says 0x008D/54V ?
    double Vupfvin = Vuprvin-1.4;
    
    double VuprMax = 8.9; // VDD thresholds
    double VupHist = 1.5;
    double VupfMax = VuprMax - VupHist;
    
    double VuvlorMax = 1.23; // EN/UVLO
    double VuvlofMax = 1.14;
    
    double Insdly = 560000; // 560 ms INS_DLY NVM register
    double tInsdly = 0.0;
    
    double VsdrMax = 0.55;
    double VsdfMax = VsdrMax - 0.08;
    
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

    int getDefaultFlags() { return FLAG_RESET; }
    public Tps1685(int xx, int yy) { super(xx, yy); }
    public Tps1685(int xa, int ya, int xb, int yb, int f,
		    StringTokenizer st) {
	super(xa, ya, xb, yb, f, st);
    }
    public EditInfo getEditInfo(int n) {
	    return super.getEditInfo(n);
	}
    void getInfo(String arr[]) {
        //super.getInfo(arr); // TBD add p ort info
	}
    
    public void setEditValue(int n, EditInfo ei) {
        super.setEditValue(n, ei);
		/*if (n==3)
		PTX = ei.textf.getText();*/
	}
    
    String dump() {
	    return super.dump();
    }
    String getChipName() { return "TPS1685 efuse"; }
    void setupPins() {
	    sizeX = 5;
	    sizeY = 8;
	    pins = new Pin[15];
	    pins[N_VIN] = new Pin(3, SIDE_W, "IN");
	    pins[N_OUT] = new Pin(2, SIDE_W, "OUT");
        pins[N_OUT].output = true;
        pins[N_OVP] = new Pin(1, SIDE_W, "OVP");
        pins[N_MODE] = new Pin(0, SIDE_W, "MODE");
        
	    //pins[N_OUT].output = pins[N_OUT].state = true;
        pins[N_TEMP] = new Pin(2, SIDE_E, "TEMP");
        //pins[N_ADDR1].output = true;
        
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
    }
    
    void delete() {
        System.out.println("TPS1685 Deleted!\n");
    }
    
    boolean nonLinear() { return true; }
    boolean hasReset() { return (flags & FLAG_RESET) != 0; }
    
    double prev_Vgs = 0.0;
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
     sim.stampNonLinear(nodes[N_TEMP]);
     sim.stampNonLinear(nodes[N_PGOOD]);
     sim.stampNonLinear(nodes[N_FLT]);
     sim.stampNonLinear(nodes[N_GND]);
     sim.stampNonLinear(nodes[N_DVDT]);
     sim.stampNonLinear(nodes[N_SWEN]);
     sim.stampNonLinear(nodes[N_IMON]);
     sim.stampNonLinear(nodes[N_MODE]);
     sim.stampNonLinear(nodes[N_ILIM]);
        //sim.stampResistor(nodes[N_VIN], nodes[N_ADDR1], 1000000);
     sim.stampResistor(nodes[N_VIN], nodes[N_MODE], 1000000);
    }

    void startIteration() {      
        
    }
    void doStep() {
        //if (volts[N_VIN] <= 0.1) {
        //    return;
        //}
        /*
         * Under Voltage
         * he device starts the operation by monitoring the VDD and IN bus
         */
        
        boolean standalone = Math.abs(volts[N_MODE]) > 0.3;

        if (standalone) {
            System.out.println("Warning TPS1685 standalone is not implemented!");
            return;
        }

        boolean curr_swen = Math.abs(volts[N_SWEN]) > 0.3;
        boolean swen_assert = !fastTrip && !overVoltage && !stead_state_oc && !UVP;
        boolean FetOn = swen_assert && curr_swen && (tSU_TMR <= SU_TMR);
        if (UVP) {
            if (volts[N_VDD] > VuprMax && volts[N_VIN] > Vuprvin) {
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
            
            /*

            if ((Vsdf < volts[N_EN_UVLO])  && (volts[N_EN_UVLO] < VuvlofMax)) // check for output discharge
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
            }*/
            
            if ( tInsdly > Insdly ) { // sample EV/UVLO
                
                if (volts[N_EN_UVLO] > VuvlorMax) { // Device is fully ON
                    System.out.println("TPS1685 Device On! EN: " + volts[N_EN_UVLO] + "  VDD: " + volts[N_VDD] + " VIN: " + volts[N_VIN]);
                    UVP = false;
                    startup = true; // ? check 
                    tSU_TMR = 0.0; // make sure to reset startup timer
                    tInsdly = 0.0;     
                } else {
                    tInsdly = Insdly + 0.01; // wait for EN/UVLO
                }
            }
        } else {
            if (volts[N_VDD] < VupfMax || volts[N_VIN] < Vupfvin || volts[N_EN_UVLO] < VuvlofMax) { // instant shutdown
                swen_assert = FetOn = false;
                //tInsdly += (sim.timeStep * 1e6);
                if (VsdfMax < volts[N_EN_UVLO]) // check for output discharge
                {
                    if (tQOD <= 5900) { // 5.9 milliseconds
                        tQOD += (sim.timeStep * 1e6);
                    }

                    if (tQOD > 5900) {
                        // TBD Output discharge 
                    }
                } else if (VsdfMax > volts[N_EN_UVLO]) {
                    // resets latch off 
                    stead_state_oc = false;
                    fastTrip = false;
                    UVP = true;
                    System.out.println("TPS1685 UnderVoltage EN:" +  volts[N_EN_UVLO] + "  VDD: " + volts[N_VDD] + " VIN: " + volts[N_VIN] + "\n");
                }

                //if ((tInsdly > Insdly) || (Vsdf > volts[N_EN_UVLO])) {
                //    System.out.println("UnderVoltage EN:" +  volts[N_EN_UVLO] + "  VDD: " + volts[N_VDD] + " VIN: " + volts[N_VIN] + "\n");
                //    UVP = true;
                //}
            }
        }

        if (!overVoltage) {
            // check for overvoltage
            if ((volts[N_VIN] > VovprInMax) || (volts[N_OVP] > VovprMax)) { // for mode 
                tOVP += (sim.timeStep * 1e6);
            } else {
                tOVP = 0.0; // reset the time
            }

            if (tOVP > 1.5) { // 1.5us
                overVoltage = true;
            }
        } else {
            if ((volts[N_VIN] < VovpfInMax) && (volts[N_OVP] < VovpfMax)) {
                overVoltage = false;
                startup = true; // after over voltage should do dvdt
                tSU_TMR = 0.0;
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
      // sim.stampResistor(nodes[N_VIN], nodes[N_OUT], 0.05);

        // remove or replace this line in your code:
        // sim.stampResistor(nodes[N_SWEN], nodes[N_SWEN], 1000000); // <-- remove

        // debug print (enable for testing)
        boolean debug = false;
        if (true) {
            if (overVoltage){
                System.out.println("TPS1685 over voltage!");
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
       
        prev_Vgs = Vgs;
        
        if (Vgs >= VgsOnDrive) {
            startup = false; // turn off startup
            tSU_TMR = 0.0;
        }

        if (startup) {
            if ((curr_swen && !prev_swen) || ((0.0 < tSU_TMR) && (tSU_TMR <= SU_TMR))) {
                tSU_TMR += (sim.timeStep * 1e6);
                //System.out.println("Tps1685 SWEN asserted!");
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
                System.out.println("Tps1685 PG asserted!");
                pgoodAsserted = true;
                tPG = 0.0;
            }
        } else {
            /*
             * When the device is used in secondary mode (MODE = GND) in conjunction with
             * another TPS1685x device as
             * a primary device in a parallel chain, it controls the PG assertion during
             * start-up, but after the device reaches
             * steady-state, it no longer has control over the PG de-assertion
             */
            
            if (standalone && !FetOn) {
                /*
                 * The PG is de-asserted if the FET is turned off at any time during normal operation. The PG de-assertion
                    de-glitch time is tPGD.
                 * 
                 */
                tPG += (sim.timeStep * 1e6);
            } else {
                tPG = 0.0;
            }
            
            if (tPG > 3) { // 3 us
                pgoodAsserted = false;
                tPG = 0.0;
            }
        }
        
        double RPg = pgoodAsserted? 1e9: 0.01;
        double RFlt = fastTrip || stead_state_oc || (tSU_TMR > SU_TMR)? 0.01: 1e9;
        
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
        
        if (standalone) {
            double Viref = 1; // TBD set from register to pin and get from pin
            double Riref = 0.01;     // very low output impedance
            sim.stampResistor(nodes[N_IREF], nodes[N_GND], Riref);
            sim.stampCurrentSource(nodes[N_GND], nodes[N_IREF], Viref / Riref);

        }
        
        double cLrefLin = (1.1 * volts[N_IREF])/3;

        //if (volts[N_ILIM] > cLrefLin){
        //    System.out.println("OCP? :" + IOut);
        //}

        if (/*(IOut > 1) &&*/ prev_steady && FetOn/*!stead_state_oc*/) { //TBD move before FET code
            //double Isft = startup? (SFT_scale * Id_Startup) : (SFT_scale * Iocp); //

            // ceck fast trip
            if (IOut >= IFFT) {
                System.out.println("TPS1685 FFT Fast trip!: " + IOut + "Steady State: " + steadyState + " prev steady: " + prev_steady);
                // tFFT is 200 ns way less than timestep
                fastTrip = true;
            } else if (volts[N_ILIM] >= (SFT_scale * volts[N_IREF])) { // TODO startup ?
                System.out.println("TPS1685 SFT Fast trip!: " + IOut + "Steady State: " + steadyState);
                // tFFT is 400 ns way less than timestep
                fastTrip = true;
            } else if (standalone && volts[N_ILIM] >= volts[N_IREF]) { // should it be >= or > ? and during startup ?
                tOC_TIMER += (sim.timeStep * 1e6);
            } else {
                tOC_TIMER = 0;
            }
            
            if (tOC_TIMER > OC_TIMER) {
                System.out.println("TPS1685 stead_state_oc: "+ IOut);
                stead_state_oc = true;
            }
        }
        prev_steady = steadyState;
    }

    //int getPostCount() { return hasReset() ? 7 : 6; }
	int getPostCount() { return 15; }
    int getVoltageSourceCount() { return 0; }
    int getDumpType() { return 208; }
}
    
