
# dsPIC33_RGB_LED_with_HSPWM

## HS PWM ( High-Speed PWM)

### `In MCC melody settings explanation`

#### **Basic Configuration**

**⊛　Interrupt Driven**

```
Enabled  → ISR fires on each PWM event (period match, fault, trigger)
           Use when: you need precise per-cycle duty updates,
           fault handling, or ADC sync coordination

Disabled → Polling only, you update registers directly in main loop
           Use when: static color control, simple LED dimming
```
>> *For RGB LED → Disable it. You don't need per-cycle interrupts.*


#### **PWM Master Settings**

These are global defaults shared across all generators unless a generator overrides them.

**⊛　Operation Mode**

Mode | Description | Waveform | Use Case |
-----|-------------|----------|----------|
Independent Edge | Rising & falling edges set independently | Asymmetric | General PWM, LED dimming ✅ |
Variable Phase | Phase shift between generators | Phase-offset | Interleaved power converters |
Independent Edge, Dual Output | Two independent PWM outputs from one generator | Two asymmetric | H-bridge with separate control |
Center-Aligned | Counter counts up then down, pulse centered | Symmetric | Motor control, low EMI |
Double-update Center-Aligned | Center-aligned, registers update twice per cycle | Symmetric x2 | High-bandwidth current loops |
Dual Edge Center-Aligned; one update/cycle | Two independent edges, center-aligned, 1 update | Symmetric | Advanced motor control |
Dual Edge Center-Aligned; two update/cycle | Two independent edges, center-aligned, 2 updates | Symmetric | High-speed motor control |

```
Independent Edge (up-counting):

 0 ──────► PHASE ──────► DC ──────► PERIOD
           ↑              ↑
         (set)          (clear)
           |‾‾‾‾‾‾‾‾‾‾‾‾|            |‾‾‾
           |            |____________|

Center-Aligned (up-down counting):

         /\      /\
        /  \    /  \
───────/    \  /    \──────
      ↑      \/      ↑
   (set)   (clear) (set)
```
>> *For RGB LED → Independent Edge*
-----------------

**⊛　Output Mode**
Mode | PWMxH | PWMxL | Description | 
-----|-------|-------|-------------|
Independent | Free running | Free running | Each pin fully independent duty |
Complementary | Normal | Inverted + dead time | Drives high/low side FETs (motor/SMPS) |
Push-Pull | Alternates each period | Alternates each period | Transformer-driven supplies

```
Complementary (with dead time):

PWMxH:  ‾‾‾‾‾‾|___dt___|‾‾‾‾
PWMxL:  ______|‾‾‾‾‾‾‾‾|____
                ↑↑↑
             dead time gap
             (both LOW)
             prevents shoot-through

Independent:
PWMxH:  ‾‾‾‾‾|_______|‾‾‾‾‾   (its own duty)
PWMxL:  ‾‾‾‾‾‾‾‾|____|‾‾‾‾‾   (different duty)
```
>> *For RGB LED → Independent (each pin is one LED channel)*

-------------------

**⊛　Enable High Resolution Mode**   

The dsPIC33CH HSPWM has a fine interpolator that extends resolution beyond the base clock:
```
Normal mode:   Resolution = 1 / Fp        = 1 / 90MHz  = 11.1ns steps
High-Res mode: Resolution = 1 / (Fp × 8)  = 1 / 720MHz = 1.39ns steps

At 20kHz, normal resolution:
  Period counts = 90MHz / 20kHz = 4500 steps → ~11.6 bit resolution

At 20kHz, high-res mode:
  Period counts = 720MHz / 20kHz = 36000 steps → ~15.2 bit resolution
```

>> *For RGB LED → Optional. Enable it for smoother dimming at low brightness levels.*

---------------

**⊛　Input Clock Frequency**

```
This is informational — tells the PLIB what clock feeds the PWM module.
Your value: 180MHz (FOSC)
The module internally uses FOSC/2 for timing = 90MHz effective
```

-----------------------
**⊛　Requested Frequency / Duty Cycle %**
```
These are master defaults:
  Frequency → sets MPER (Master Period Register)
  Duty %    → sets MDC  (Master Duty Cycle Register)

Individual generators can INHERIT these (Use Master Period/Duty = ON)
or OVERRIDE them with their own PGxPER / PGxDC registers.
```
>> *Set Master Duty = 0%. You will set per-generator duty in code.*

#### *PWM Generator Settings (Per Generator)*

**⊛　Use Generator**   

Enables/instantiates PG1 (PWM Generator 1). Enable for each RGB channel.

--------

**⊛　Enable PWM during Initialization**

```
ON  → PWMxH/L pins go active immediately when PGEN bit is set
OFF → Pin stays tristated until you manually enable it in code

Recommendation: OFF → gives you control over when LEDs turn on
```

--------

**⊛　Use Master Period / Use Master Duty Cycle**
```
Use Master Period ON   → PGxPER is ignored, uses MPER
                  OFF  → PGxPER sets this generator's own frequency

Use Master Duty   ON   → PGxDC is ignored, uses MDC (all generators
                        share the same brightness — NOT what you want)
                  OFF → PGxDC sets this generator's individual duty ✅
```

>> *For RGB:*    
>> *Use Master Period   → ON  (all 3 channels share 20kHz)*   
>> *Use Master Duty     → OFF (each channel needs its own brightness)*

------------------

**⊛　Enable High Resolution (per generator)**  
Same as master high-res toggle but per-generator. Match whatever you set in master.

-------------------

**⊛　PWM Operation Mode / Output Mode (per generator)**    
Same options as master : these override the master setting for this generator.
```
Set to: Independent Edge / Independent
(same as master for RGB use case)
```

-----------------

**⊛　Dead Time Low / Dead Time High**
```
Only relevant for Complementary mode.
Dead time = brief window where BOTH outputs are OFF
to prevent shoot-through in transistor bridges.

For RGB LED (Independent mode) → Leave both at 0
```

-------------------

**⊛　Master Update Enable (MSTEN)**
```
ON  → This generator broadcasts an update request to ALL
      generators that have UPDREQ listening enabled.
      Used to synchronize multi-generator duty updates atomically.

OFF → This generator updates independently.

For RGB LED → OFF (no sync needed between channels)
```

-----------

**⊛　Data Update Settings**  
Controls when a newly written duty cycle value takes effect:

Setting | Behavior |
--------|----------|
Immediate | New duty takes effect instantly (mid-cycle possible) |
SOC (Start of Cycle) | Latches at next period boundary ✅ glitch-free |
Client immediate | Waits for master's update trigger, then immediate |
Client SOC | Waits for master's update trigger, then at SOC |

```
Immediate:
  Write PGxDC = new ──► takes effect NOW (possible glitch)

SOC:
  Write PGxDC = new ──► waits ──► latches at period end ──► clean transition
                                       ↑
                                  no mid-cycle glitch
```

>> *For RGB LED → SOC (clean, glitch-free color transitions)*

----------------------

**⊛　Update Trigger**

```
When SOC update mode is used, what event triggers the latch:

Trigger A    → Latch when Trigger A compare fires
Phase        → Latch at phase event
Duty Cycle   → Latch when duty compare fires
Manual       → Latch when you manually set UPDREQ bit in code ✅

For RGB LED → Manual (you control when update happens)
```

----------------------

**⊛　PWM-H / PWM-L Override**  
Forces the pin to a known state regardless of PWM:

Setting | Result |
--------|--------|
Disabled | Pin follows PWM waveform normally ✅ |
High | Pin forced HIGH (LED full on) |
Low | Pin forced LOW (LED off) |

>> *Use for: safe startup state, fault recovery, testing.*
>> *For RGB → Disabled (normal PWM operation)*

-----------------------

**⊛　PWM-H / PWM-L Polarity**

```
Active-High → PWM HIGH = LED ON  (common anode: use Active-Low)
Active-Low  → PWM HIGH = LED OFF (common cathode: use Active-High)

Check your schematic:
  LED anode  → 3.3V, cathode → pin: Active-Low  polarity
  LED cathode → GND, anode  → pin: Active-High polarity ✅ (most common)
```

------------------------

**⊛　Fault Input Source / Polarity**
```
Monitors a signal; if fault asserted → PWM output goes to override state.

For RGB LED → Set Source to "Tied to 0" (fault disabled)
              No need for fault protection on LEDs
```

-----------------------

**⊛　Start of Cycle (SOC) Trigger**  
Defines what starts (or resets) this generator's time base:

Setting | Use |
--------|-----|
Self-trigger | Generator runs on its own, free-running ✅ |
TRIG bit | Waits for software trigger |
PGx trigger | Daisy-chained from another generator |

>> *For RGB LED → Self-trigger(each generator runs independently)*

-----------------------

**⊛ Trigger Output Selection + Compare Values (A/B/C)**

```
The HSPWM can fire triggers at specific points in the PWM cycle.
These triggers can start ADC conversions at precise moments.

Trigger A/B/C Compare = timer count value at which trigger fires

Example: Trigger A at midpoint of ON-time → ideal ADC sample point
         for current sensing in SMPS

For RGB LED → Not needed unless you want ADC sync.
             Leave disabled.
```

-----------------------

**⊛ Mapping PWM Output Pins (PPS for HSPWM)**  
Unlike SCCP, HSPWM outputs are mapped via the Pin Manager in MCC, not manually in code.  

In MCC Pin Manager Grid:   
```
PWM Generator 1 → PWM1H → assign to RB14  (Red)
PWM Generator 2 → PWM2H → assign to RB12  (Green)
PWM Generator 3 → PWM3H → assign to RB10 (Blue)
```

You don't write these manually when using MCC ➡ just assign in the grid.   

Check in Pin Manager:   
```
RB14,  RB12,  RB10 → Direction: Output
RB14,  RB12,  RB10 → Analog: Disabled (Digital mode)
```

----------------------

#### Recommended Settings Summary for RGB LED

Setting | Value |
--------|-------|
Interrupt Driven | ❌ Disabled |
Operation Mode | Independent Edge | 
Output Mode | Independent | 
High Resolution | ✅ Optional (better dimming) | 
Master Frequency | 20kHz | 
Master Duty | 0% |
Use Master Period | ✅ ON |
Use Master Duty | ❌ OFF |
Enable during Init | ❌ OFF |
Dead Time |0 |
MSTEN | ❌ OFF | 
Data Update | SOC |
Update Trigger | Manual |
Override H/L | Disabled |
Polarity H | Active-High (common cathode) | 
Fault Source | Tied to 0|
SOC Trigger | Self-trigger | 
ADC Triggers | Disabled |











