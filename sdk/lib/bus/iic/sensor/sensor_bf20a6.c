#include "sys_config.h"
#include "typesdef.h"
#include "lib/video/dvp/cmos_sensor/csi.h"
#include "tx_platform.h"
#include "list.h"
#include "dev.h"
#include "hal/i2c.h"


#if DEV_SENSOR_BF20A6

/*
 * BYD BF20A6 (1/10" VGA SOC CMOS sensor, DVP/SPI) init table.
 *
 * Register meanings below are taken from the official BYD Semiconductor
 * BF20A6 datasheet (WI-D06F09-H-0053 Rev.A/5). Base sequence ported from
 * Espressif's esp32-camera BF20A6 driver, adjusted for 24 MHz XCLK and
 * 8-bit DVP timing on this platform.
 */
SENSOR_INIT_SECTION static const unsigned char bf20a6InitTable[CMOS_INIT_LEN]=
{
	0xf2,0x01,	// SCCB_RESET: reset all registers to default
	0x12,0x20,	// COM0: YUV422 output (bit0=0), bayer path
	0x3a,0x00,	// TSLB: serial_mode = DVP
	0xe1,0x92,	// REG_DIV: bit4=0 (VCLK not inverted; was 0x92)
	0xe3,0x12,	// REG_PLL: pre_sel x=8 (Fref=3MHz @ 24MHz XCLK), post_div z=1, bypass=0 (was 0x12)
	0xe0,0x00,	// REG_PD: power on
	0x2a,0x98,	// SC_CNTL3
	0xcd,0x17,	// SH_Timing
	0xc0,0x10,	// SH_Timing
	0xc6,0x1d,	// SH_Timing
	0x10,0x35,	// SH_Timing
	0xe2,0x09,	// REG_DIV2: VCLK delay bits[4:3]=01 (try 0x01/0x11/0x19 if edge glitches remain)
	0xe4,0x72,	// REG_BIAS
	0xe5,0x22,	// REG_BIAS2
	0xe6,0x24,	// REG_COM
	0xe7,0x64,	// REG_COM2
	0xe8,0xa2,	// REG_COM3 (DVP output drive; SPI would be 0xf2)
	0x4a,0x00,	// SC_CNTL0D: mirror=0, vflip=0 (also see bf20a6_rotate())
	0x00,0x03,	// MODE_CNTL
	0x1f,0x02,	// AVER_TAR_E
	0x22,0x02,	// AVER_TAR_O
	0x0c,0x31,	// AVER_LOCK
	0x00,0x00,	// MODE_CNTL
	0x60,0x81,	// AVER_E_I2C
	0x61,0x81,	// AVER_O_I2C
	0xa0,0x08,	// AWB_CTR_SET
	0x01,0x1a,	// BLUE_GAIN
	0x02,0x15,	// RED_GAIN
	0x13,0x08,	// COM8: AEC enable
	0x8a,0x96,	// INT_STEP_50
	0x8b,0x06,	// INT_STEP
	0x87,0x18,	// GLB_GAIN0
	0x34,0x48,	// R_COEF (lens shading)
	0x35,0x40,	// G_COEF
	0x36,0x40,	// B_COEF
	0x71,0x44,	// BpcCtr
	0x72,0x48,	// DenCtr1
	0x74,0xa2,	// DenCtr3
	0x75,0xa9,	// DenCtr4
	0x78,0x12,	// EgeCtr2
	0x79,0xa0,	// EgeCtr3
	0x7a,0x94,	// EgeCtr4
	0x7c,0x97,	// COM_SEL1
	0x40,0x30,	// k0  (gamma)
	0x41,0x30,	// k1
	0x42,0x28,	// k2
	0x43,0x1f,	// k3
	0x44,0x1c,	// k4
	0x45,0x16,	// k5
	0x46,0x13,	// k6
	0x47,0x10,	// k7
	0x48,0x0d,	// k8
	0x49,0x0c,	// k9
	0x4b,0x0a,	// k10
	0x4c,0x0b,	// k11
	0x4e,0x09,	// k12
	0x4f,0x08,	// k13
	0x50,0x08,	// k14
	0x5f,0x29,	// AWB_SPEED / OUTDOOR_EN / GNGAINREG
	0x23,0x33,	// GLGAINREG
	0xa1,0x10,	// AWB_TH1_SET
	0xa2,0x0d,	// BLU_GAIN_TH1
	0xa3,0x30,	// BLU_GAIN_TH2
	0xa4,0x06,	// RED_GAIN_TH1
	0xa5,0x22,	// RED_GAIN_TH2
	0xa6,0x56,	// COUNT_EN
	0xa7,0x18,	// BASE_B_GAIN
	0xa8,0x1a,	// BASE_R_GAIN
	0xa9,0x12,	// AWB_GB_LIM
	0xaa,0x12,	// AWB_GR_LIM
	0xab,0x16,	// AWB_BR_LIM
	0xac,0xb1,	// F_GAIN_TH_H
	0xba,0x12,	// AWB_CB_LIM1
	0xbb,0x12,	// AWB_CR_LIM1
	0xad,0x12,	// AWB_G_LIM
	0xae,0x56,	// F_GAIN_TH_H
	0xaf,0x0a,	// DIG_SLOPE
	0x3b,0x30,	// AWB_CB_LIM2
	0x3c,0x12,	// AWB_CR_LIM2
	0x3d,0x22,	// AWB_GR_LIM2
	0x3e,0x3f,	// AWB_BR_LIM2
	0x3f,0x28,	// AWB_BR_LIM2 (BR)
	0xb8,0xc3,	// GAIN_DIFF / COLOR_CTRL
	0xb9,0xa3,	// SKIN_GAIN_TH
	0x39,0x47,	// PURE_TH
	0x26,0x13,	// BLUE_GAIN_LOW_OUT
	0x27,0x16,	// BLUE_GAIN_HIGH_OUT
	0x28,0x14,	// RED_GAIN_LOW_OUT
	0x29,0x18,	// RED_GAIN_HIGH_OUT
	0xee,0x0d,	// P_TH
	0x13,0x05,	// COM8
	0x24,0x3c,	// AE_TAR1
	0x81,0x20,	// GLB_MIN1D
	0x82,0x40,	// GLB_MAX1D
	0x83,0x30,	// GLB_MIN2D
	0x84,0x58,	// GLB_MAX2D
	0x85,0x30,	// GLB_MIN3D
	0x92,0x08,	// GLB_HIGH
	0x86,0x30,	// GLB_MAX3D
	0x8a,0x96,	// INT_STEP_50
	0x91,0xff,	// GAIN_END_4D
	0x94,0x62,	// TAR_BASE0
	0x9a,0x18,	// INT_TIM_TH (outdoor threshold)
	0xf0,0x45,	// INT_MAX_I2C -- integral time control, affects framerate
	0x51,0x17,	// TARGET1 (normal light color correction)
	0x52,0x03,	// TARGET2
	0x53,0x5f,	// TARGET3
	0x54,0x47,	// TARGET4
	0x55,0x66,	// TARGET5
	0x56,0x0f,	// TARGET6
	0x7e,0x14,	// TARGET_SIGN2
	0x57,0x36,	// TARGET1_SK (A-light color correction)
	0x58,0x2a,	// TARGET2_SK
	0x59,0xaa,	// TARGET3_SK
	0x5a,0xa8,	// TARGET4_SK
	0x5b,0x43,	// TARGET5_SK
	0x5c,0x10,	// TARGET6_SK
	0x5d,0x00,	// TARGET_H
	0x7d,0x36,	// TARGET_SIGN1
	0x5e,0x10,	// GLB_GAIN_TH
	0xd6,0x88,	// Y_COEF (contrast)
	0xd5,0x20,	// CON_CTRL1 (brightness)
	0xb0,0x00,	// SAT_CTRL1 (low light ctrl)
	0xb5,0x08,	// SAT_GAIN_TH
	0xb1,0xc8,	// CB_COEF_NF (saturation)
	0xb2,0xc0,	// CR_COEF_NF
	0xb3,0xd0,	// CB_COEF_F
	0xb4,0xb0,	// CR_COEF_F
	0x32,0x10,	// SC_CNTL1
	0xa0,0x09,	// AWB_CTR_SET: AWB_ENABLE=1
	0x00,0x03,	// MODE_CNTL
	0x0b,0x02,	// COM3
        //0xb6,0x20,	// TEST_MODE: uncomment for vertical gradual ramp if wrap persists
-1,-1};

extern struct i2c_device *iic_test;

/*
 * Mirror / vertical flip.
 * SC_CNTL0D (0x4a): bit[3] = Mirror, bit[2] = Vertical flip.
 */
static void bf20a6_rotate(uint32 r)
{
	unsigned char buf[2];
	buf[0] = 0x4a;
	buf[1] = r ? 0x0c : 0x00;
	i2c_write(iic_test,(int8 *)buf,1,(int8 *)&buf[1],1);
}

/*
 * VBLANK_PIX[12:0]: 0x03[4:0] (high bits) + 0x2b[7:0] (low bits)
 * LINE_LENGTH_OUT[10:0]: 0xcc[2:0] (high bits) + 0xcb[7:0] (low bits)
 */
uint32 bf20a6_hvblank(int8 dh,int8 dv)
{
#define HBLANK_BASE	0x190UL
#define VBLANK_BASE	0x000UL
		uint32 i;
		int32 h = (int32)HBLANK_BASE + dh; if(h < 0) h = 0;
		int32 v = (int32)VBLANK_BASE + dv; if(v < 0) v = 0;
		const uint8 t[][2] = {
			{0x2b,v & 0xff},
			{0xcb,h & 0xff},
			{0xcc,(h >> 8) & 0x07},
			{0x03,(v >> 8) & 0x1f},
		};

	for(i=0;i<4;i++)
		i2c_write(iic_test,(int8 *)&t[i][0],1,(int8 *)&t[i][1],1);

	return (h<<16)|v;
}

SENSOR_OP_SECTION const _Sensor_Adpt_ bf20a6_cmd=
{
	.typ = 1, //YUV
	.pixelw = 640,
	.pixelh= 480,
	.hsyn = 1,
	.vsyn = 1,
	.rduline = 0,
	.rawwide = 0, //8-bit DVP (BF20A6 CSP-20 only has D[7:0])
	.colrarray = 2, //0:_RGRG_ 1:_GRGR_,2:_BGBG_,3:_GBGB_
	.init = (uint8 *)bf20a6InitTable,
	.rotate_adapt = {0},
	.mclk = 24000000,
	.p_fun_adapt = {bf20a6_rotate,bf20a6_hvblank,NULL},
	.p_xc7016_adapt = {NULL},

};

const _Sensor_Ident_ bf20a6_init=
{
	0x20,0xdc,0xdd,0x01,0x01,0xfc,//bf20a6
};

#endif
