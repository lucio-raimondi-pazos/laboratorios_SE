-- Copyright (C) 2020  Intel Corporation. All rights reserved.
-- Your use of Intel Corporation's design tools, logic functions 
-- and other software and tools, and any partner logic 
-- functions, and any output files from any of the foregoing 
-- (including device programming or simulation files), and any 
-- associated documentation or information are expressly subject 
-- to the terms and conditions of the Intel Program License 
-- Subscription Agreement, the Intel Quartus Prime License Agreement,
-- the Intel FPGA IP License Agreement, or other applicable license
-- agreement, including, without limitation, that your use is for
-- the sole purpose of programming logic devices manufactured by
-- Intel and sold by Intel or its authorized distributors.  Please
-- refer to the applicable agreement for further details, at
-- https://fpgasoftware.intel.com/eula.

-- PROGRAM		"Quartus Prime"
-- VERSION		"Version 20.1.1 Build 720 11/11/2020 SJ Lite Edition"
-- CREATED		"Thu Nov 26 18:18:01 2026"

LIBRARY ieee;
USE ieee.std_logic_1164.all; 

LIBRARY work;

ENTITY four_bit_adder IS 
	PORT
	(
		b1 :  IN  STD_LOGIC;
		b2 :  IN  STD_LOGIC;
		b3 :  IN  STD_LOGIC;
		b4 :  IN  STD_LOGIC;
		a1 :  IN  STD_LOGIC;
		a2 :  IN  STD_LOGIC;
		a3 :  IN  STD_LOGIC;
		a4 :  IN  STD_LOGIC;
		Cin :  IN  STD_LOGIC;
		s4 :  OUT  STD_LOGIC;
		s3 :  OUT  STD_LOGIC;
		s2 :  OUT  STD_LOGIC;
		s1 :  OUT  STD_LOGIC;
		Cout :  OUT  STD_LOGIC
	);
END four_bit_adder;

ARCHITECTURE bdf_type OF four_bit_adder IS 

COMPONENT full_adder
	PORT(A : IN STD_LOGIC;
		 B : IN STD_LOGIC;
		 Cin : IN STD_LOGIC;
		 S : OUT STD_LOGIC;
		 Cout : OUT STD_LOGIC
	);
END COMPONENT;

SIGNAL	SYNTHESIZED_WIRE_0 :  STD_LOGIC;
SIGNAL	SYNTHESIZED_WIRE_1 :  STD_LOGIC;
SIGNAL	SYNTHESIZED_WIRE_2 :  STD_LOGIC;


BEGIN 



b2v_inst : full_adder
PORT MAP(A => b1,
		 B => a1,
		 Cin => Cin,
		 S => s1,
		 Cout => SYNTHESIZED_WIRE_0);


b2v_inst4 : full_adder
PORT MAP(A => b2,
		 B => a2,
		 Cin => SYNTHESIZED_WIRE_0,
		 S => s2,
		 Cout => SYNTHESIZED_WIRE_1);


b2v_inst5 : full_adder
PORT MAP(A => b3,
		 B => a3,
		 Cin => SYNTHESIZED_WIRE_1,
		 S => s3,
		 Cout => SYNTHESIZED_WIRE_2);


b2v_inst6 : full_adder
PORT MAP(A => b4,
		 B => a4,
		 Cin => SYNTHESIZED_WIRE_2,
		 S => s4,
		 Cout => Cout);


END bdf_type;