	example u0 (
		.clk_clk             (<connected-to-clk_clk>),             //          clk.clk
		.i2c_external_sda_in (<connected-to-i2c_external_sda_in>), // i2c_external.sda_in
		.i2c_external_scl_in (<connected-to-i2c_external_scl_in>), //             .scl_in
		.i2c_external_sda_oe (<connected-to-i2c_external_sda_oe>), //             .sda_oe
		.i2c_external_scl_oe (<connected-to-i2c_external_scl_oe>), //             .scl_oe
		.irq_export          (<connected-to-irq_export>),          //          irq.export
		.reset_n_reset_n     (<connected-to-reset_n_reset_n>)      //      reset_n.reset_n
	);

