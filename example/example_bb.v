
module example (
	clk_clk,
	i2c_external_sda_in,
	i2c_external_scl_in,
	i2c_external_sda_oe,
	i2c_external_scl_oe,
	irq_export,
	reset_n_reset_n);	

	input		clk_clk;
	input		i2c_external_sda_in;
	input		i2c_external_scl_in;
	output		i2c_external_sda_oe;
	output		i2c_external_scl_oe;
	input	[7:0]	irq_export;
	input		reset_n_reset_n;
endmodule
