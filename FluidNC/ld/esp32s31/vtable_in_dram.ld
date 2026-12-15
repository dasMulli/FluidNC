/* List of files and sections to place in RAM instead of FLASH */
/* See README.md in this directory for a complete explanation */

    *Laser.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)

    /* All files whose name ends with Spindle.cpp */
    **Spindle.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)

    /* Motors */
    *Motor.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *Dynamixel2.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *MotorDriver.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *NullMotor.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *RcServo.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *Servo.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *Solenoid.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *StandardStepper.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *StepStick.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *TMC*Driver.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *TrinamicBase.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *TrinamicSpiDriver.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *TrinamicUartDriver.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *UnipolarMotor.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)

    /* Pin Details */
    **Detail.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *PwmPin.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
    *Pin.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
	*PinExtenderDriver.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
	*Extender.cpp.o(.rodata .rodata.* .srodata .srodata.* .data.rel.ro .data.rel.ro.*)
