#include "main.h"
#include "devices.h" 


/**
 * A callback function for LLEMU's center button.
 *
 * When this callback is fired, it will toggle line 2 of the LCD text between
 * "I was pressed!" and nothing.
 */
void on_center_button() {
	static bool pressed = false;
	pressed = !pressed;
	if (pressed) {
		pros::lcd::set_text(2, "I was pressed!");
	} else {
		pros::lcd::clear_line(2);
	}
}

/**
 * Runs initialization code. This occurs as soon as the program is started.
 *
 * All other competition modes are blocked by initialize; it is recommended
 * to keep execution time for this mode under a few seconds.
 */
void initialize() {
	pros::lcd::initialize();
	pros::lcd::set_text(1, "VEX Override");
	pros::lcd::register_btn1_cb(on_center_button);
	initialize_bar_motor_brakes(); // initialize the bar motors to hold their positions when stopped
	chassis.calibrate();  // calibrate the chassis sensors
}

/**
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol. When
 * the robot is enabled, this task will exit.
 */
void disabled() {}

/**
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol
 * starts.
 */
void competition_initialize() {}

/**
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task, not re-start it
 * from where it left off.
 */
void autonomous() {
	chassis.setPose(0, 0, 0); // set the pose of the robot to x = 0, y = 0, theta = 0
}
/**
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the
 * operator control task will be stopped. Re-enabling the robot will restart the
 * task, not resume it from where it left off.
 */
void liftControl(pros::Controller& master) {

    if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
		left_bar_motor.move(100);
		right_bar_motor.move(100);
        // Raise DR4B
    }
    else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
		left_bar_motor.move(-100);
		right_bar_motor.move(-100);
        // Lower DR4B
    }
    else {
		left_bar_motor.move(0);
		right_bar_motor.move(0);
        // Stop DR4B
    }


}

const double claw_open_position = 0;
const double claw_closed_position = 120;
const int claw_velocity = 100;

const double claw_open_position = 20;// temporary claw values
const double claw_closed_position = 185;// temporary claw values
//caculate difference
const double claw_rotation =
    fabs(claw_closed_position - claw_open_position);

void clawControl(pros::Controller& master) {

    static bool clawClosed = false;

    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) {

        clawClosed = !clawClosed;

        if (clawClosed) {
            claw_motor.move_absolute(claw_closed_position, claw_velocity);
        }
        else {
            claw_motor.move_absolute(claw_open_position, claw_velocity);
        }
    }
}// temporary claw values


int applyDeadband(int value) {
    if (value > -5 && value < 5) {
        return 0;
    }

    return value;
}


void displayClawPosition() {
    double claw_position = claw_motor.get_position();

    pros::lcd::print(3, "Claw: %.1f degrees", claw_position);
}

void opcontrol() {
    // Connect to the main controller
	pros::Controller master(pros::E_CONTROLLER_MASTER);

    while (true) {
		clawControl(master);//controls the claw motor button on controller
		liftControl(master);//controls the lift motors button on controller
        int dir = applyDeadband(master.get_analog(ANALOG_LEFT_Y));
		int turn = applyDeadband(master.get_analog(ANALOG_RIGHT_X));

        // Calculate the power for each side
        int left_power = dir - turn;
        int right_power = dir + turn;

        // Keep motor commands within -127 to 127
        if (left_power > 127) left_power = 127;
        if (left_power < -127) left_power = -127;

        if (right_power > 127) right_power = 127;
        if (right_power < -127) right_power = -127;

        // Send commands to the drivetrain
        left_motor_group.move(left_power);
        right_motor_group.move(right_power);

		displayClawPosition();

        // Run the loop every 20 milliseconds
        pros::delay(20);
    }
}

drivetrain is 18 inches and 15 inches