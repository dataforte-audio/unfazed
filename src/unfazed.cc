// generated from file 'src/unfazed.dsp' by dsp2cc:
// Code generated with Faust 2.85.9 (https://faust.grame.fr)


namespace unfazed {

class Dsp: public PluginLV2 {
private:
	uint32_t fSampleRate;
	double fVec0[2];
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT	*fHslider0_;
	double fRec8[2];
	double fConst0;
	double fConst1;
	double fRec0[2];
	double fRec1[2];
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT	*fHslider1_;
	double fRec9[2];
	double fVec1[2];
	double fConst2;
	double fConst3;
	double fConst4;
	double fRec10[2];
	double fConst5;
	double fConst6;
	double fConst7;
	double fConst8;
	double fConst9;
	double fConst10;
	double fRec2[2];
	double fRec3[2];
	FAUSTFLOAT fEntry0;
	FAUSTFLOAT	*fEntry0_;
	double fRec4[2];
	double fRec5[2];
	double fRec6[2];
	double fVec2[2];
	double fConst11;
	double fConst12;
	double fConst13;
	double fRec11[2];

	void connect(uint32_t port,void* data);
	void clear_state_f();
	void init(uint32_t sample_rate);
	void compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0);

	static void clear_state_f_static(PluginLV2*);
	static void init_static(uint32_t sample_rate, PluginLV2*);
	static void compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2*);
	static void del_instance(PluginLV2 *p);
	static void connect_static(uint32_t port,void* data, PluginLV2 *p);
public:
	Dsp();
	~Dsp();
};



Dsp::Dsp()
	: PluginLV2() {
	version = PLUGINLV2_VERSION;
	id = "unfazed";
	name = N_("Unfazed");
	mono_audio = compute_static;
	stereo_audio = 0;
	set_samplerate = init_static;
	activate_plugin = 0;
	connect_ports = connect_static;
	clear_state = clear_state_f_static;
	delete_instance = del_instance;
}

Dsp::~Dsp() {
}

inline void Dsp::clear_state_f()
{
	for (int l0 = 0; l0 < 2; l0 = l0 + 1) fVec0[l0] = 0.0;
	for (int l1 = 0; l1 < 2; l1 = l1 + 1) fRec8[l1] = 0.0;
	for (int l2 = 0; l2 < 2; l2 = l2 + 1) fRec0[l2] = 0.0;
	for (int l3 = 0; l3 < 2; l3 = l3 + 1) fRec1[l3] = 0.0;
	for (int l4 = 0; l4 < 2; l4 = l4 + 1) fRec9[l4] = 0.0;
	for (int l5 = 0; l5 < 2; l5 = l5 + 1) fVec1[l5] = 0.0;
	for (int l6 = 0; l6 < 2; l6 = l6 + 1) fRec10[l6] = 0.0;
	for (int l7 = 0; l7 < 2; l7 = l7 + 1) fRec2[l7] = 0.0;
	for (int l8 = 0; l8 < 2; l8 = l8 + 1) fRec3[l8] = 0.0;
	for (int l9 = 0; l9 < 2; l9 = l9 + 1) fRec4[l9] = 0.0;
	for (int l10 = 0; l10 < 2; l10 = l10 + 1) fRec5[l10] = 0.0;
	for (int l11 = 0; l11 < 2; l11 = l11 + 1) fRec6[l11] = 0.0;
	for (int l12 = 0; l12 < 2; l12 = l12 + 1) fVec2[l12] = 0.0;
	for (int l13 = 0; l13 < 2; l13 = l13 + 1) fRec11[l13] = 0.0;
}

void Dsp::clear_state_f_static(PluginLV2 *p)
{
	static_cast<Dsp*>(p)->clear_state_f();
}

inline void Dsp::init(uint32_t sample_rate)
{
	fSampleRate = sample_rate;
	fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, static_cast<double>(fSampleRate)));
	fConst1 = 0.017094017094017096 / fConst0;
	fConst2 = 1.0 / std::tan(104.16666666666667 / fConst0);
	fConst3 = 1.0 - fConst2;
	fConst4 = 1.0 / (fConst2 + 1.0);
	fConst5 = 9.204166666666666e-08 * fConst0;
	fConst6 = 9.4e-08 * fConst0;
	fConst7 = fConst6 + 4.545454545454545e-05;
	fConst8 = 2.0 / fConst7;
	fConst9 = 1.0 / fConst7;
	fConst10 = 1.88e-07 * fConst0;
	fConst11 = 1.0 / std::tan(69.11503837897544 / fConst0);
	fConst12 = 1.0 - fConst11;
	fConst13 = 1.0 / (fConst11 + 1.0);
	clear_state_f();
}

void Dsp::init_static(uint32_t sample_rate, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->init(sample_rate);
}

void always_inline Dsp::compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0)
{
#define fHslider0 (*fHslider0_)
#define fHslider1 (*fHslider1_)
#define fEntry0 (*fEntry0_)
	double fSlow0 = 0.0010000000000000009 * static_cast<double>(fHslider0);
	double fSlow1 = 0.0010000000000000009 * static_cast<double>(fHslider1);
	double fSlow2 = static_cast<double>(fEntry0);
	double fSlow3 = ((fSlow2 < 0.5) ? 0.0 : ((fSlow2 < 1.5) ? 0.45454545454545453 : 0.5555555555555556));
	for (int i0 = 0; i0 < count; i0 = i0 + 1) {
		fVec0[0] = 1.0;
		int iTemp0 = (1.0 - fVec0[1]) > 0.5;
		fRec8[0] = fSlow0 + 0.999 * fRec8[1];
		double fTemp1 = 5e+05 * mydsp_faustpower3_f(1.0 - std::max<double>(0.0, std::min<double>(1.0, 0.1 * fRec8[0])));
		double fTemp2 = fTemp1 + 6.8e+03;
		int iTemp3 = fRec1[1] > 4.95483870967742;
		double fTemp4 = 1.0 / fTemp2 + 2.564102564102564e-07;
		double fTemp5 = ((iTemp0) ? 5.1 : fRec0[1] + (((iTemp3) ? (8.3 / fTemp2 + 1.3076923076923077e-06) / fTemp4 : (0.7 / fTemp2 + 1.3076923076923077e-06) / fTemp4) - fRec0[1]) * (1.0 - std::exp(-(fConst1 * ((fTemp1 + 3.9068e+06) / fTemp2)))));
		fRec0[0] = fTemp5;
		fRec1[0] = ((iTemp0) ? 8.3 : ((iTemp3) ? ((fTemp5 >= 5.874193548387097) ? 0.7 : fRec1[1]) : ((fTemp5 <= 4.035483870967742) ? 8.3 : fRec1[1])));
		fRec9[0] = fSlow1 + 0.999 * fRec9[1];
		double fTemp6 = std::max<double>(0.016315789473684207 * fRec9[0] * (fTemp5 + -4.95483870967742) + 0.10999999999999988, 1e-06);
		double fTemp7 = static_cast<double>(input0[i0]);
		fVec1[0] = fTemp7;
		fRec10[0] = -(fConst4 * (fConst3 * fRec10[1] - fConst2 * (fTemp7 - fVec1[1])));
		double fTemp8 = fConst5 * fRec10[0] + fRec2[1];
		double fTemp9 = tanh(fConst8 * (fTemp8 / fTemp6));
		double fTemp10 = mydsp_faustpower2_f(fTemp6);
		double fTemp11 = 0.0011342155009451797 * (fTemp10 * fTemp9 / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp9)) + 4.545454545454545e-05));
		double fTemp12 = 0.9791666666666666 * fRec10[0];
		double fTemp13 = fConst9 * fTemp8;
		double fTemp14 = fTemp13 - fTemp11;
		double fTemp15 = tanh(2.0 * (fTemp14 / fTemp6));
		double fTemp16 = (fConst7 * fTemp14 + 0.0011342155009451797 * fTemp10 * fTemp15 - fTemp8) / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp15)) + 4.545454545454545e-05);
		fRec2[0] = fConst10 * (fTemp13 - (fTemp16 + fTemp12 + fTemp11)) - fRec2[1];
		double fTemp17 = fTemp13 - (fTemp11 + fTemp16);
		double fTemp18 = 2.0 * fTemp17;
		double fTemp19 = fConst6 * (fTemp18 - fTemp12) + fRec3[1];
		double fTemp20 = tanh(fConst8 * (fTemp19 / fTemp6));
		double fTemp21 = 0.0011342155009451797 * (fTemp10 * fTemp20 / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp20)) + 4.545454545454545e-05));
		double fTemp22 = fConst9 * fTemp19;
		double fTemp23 = fTemp22 - fTemp21;
		double fTemp24 = tanh(2.0 * (fTemp23 / fTemp6));
		double fTemp25 = (fConst7 * fTemp23 + 0.0011342155009451797 * fTemp10 * fTemp24 - fTemp19) / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp24)) + 4.545454545454545e-05);
		fRec3[0] = fConst10 * (fTemp12 + fTemp22 - (fTemp25 + fTemp18 + fTemp21)) - fRec3[1];
		double fTemp26 = fTemp21 + fTemp25;
		double fTemp27 = fTemp17 - (fTemp22 - fTemp26);
		double fTemp28 = 2.0 * fTemp27;
		double fTemp29 = fSlow3 * (fTemp22 - (fTemp26 + fRec6[1]));
		double fTemp30 = fTemp12 + fTemp29;
		double fTemp31 = fConst6 * (fTemp30 - fTemp28) + fRec4[1];
		double fTemp32 = tanh(fConst8 * (fTemp31 / fTemp6));
		double fTemp33 = 0.0011342155009451797 * (fTemp10 * fTemp32 / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp32)) + 4.545454545454545e-05));
		double fTemp34 = fConst9 * fTemp31;
		double fTemp35 = fTemp34 - fTemp33;
		double fTemp36 = tanh(2.0 * (fTemp35 / fTemp6));
		double fTemp37 = (fConst7 * fTemp35 + 0.0011342155009451797 * fTemp10 * fTemp36 - fTemp31) / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp36)) + 4.545454545454545e-05);
		fRec4[0] = fConst10 * (fTemp28 + fTemp34 - (fTemp37 + fTemp30 + fTemp33)) - fRec4[1];
		double fTemp38 = fTemp27 + (fTemp34 - (fTemp33 + fTemp37));
		double fTemp39 = 2.0 * fTemp38;
		double fTemp40 = fConst6 * (fTemp39 - fTemp30) + fRec5[1];
		double fTemp41 = tanh(fConst8 * (fTemp40 / fTemp6));
		double fTemp42 = 0.0011342155009451797 * (fTemp10 * fTemp41 / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp41)) + 4.545454545454545e-05));
		double fTemp43 = fConst9 * fTemp40;
		double fTemp44 = fTemp43 - fTemp42;
		double fTemp45 = tanh(2.0 * (fTemp44 / fTemp6));
		double fTemp46 = (fConst7 * fTemp44 + 0.0011342155009451797 * fTemp10 * fTemp45 - fTemp40) / (fConst6 + 0.0022684310018903594 * fTemp6 * (1.0 - mydsp_faustpower2_f(fTemp45)) + 4.545454545454545e-05);
		fRec5[0] = fConst10 * (fTemp30 + fTemp43 - (fTemp46 + fTemp39 + fTemp42)) - fRec5[1];
		double fTemp47 = 2.0 * (fTemp38 - (fTemp43 - (fTemp42 + fTemp46)));
		fRec6[0] = fTemp30 - fTemp47;
		double fTemp48 = fTemp29 + 1.9583333333333333 * fRec10[0] - fTemp47;
		fVec2[0] = fTemp48;
		fRec11[0] = -(fConst13 * (fConst12 * fRec11[1] + fConst11 * (fTemp48 - fVec2[1])));
		double fRec7 = 0.54 * fRec11[0];
		output0[i0] = static_cast<FAUSTFLOAT>(fRec7);
		fVec0[1] = fVec0[0];
		fRec8[1] = fRec8[0];
		fRec0[1] = fRec0[0];
		fRec1[1] = fRec1[0];
		fRec9[1] = fRec9[0];
		fVec1[1] = fVec1[0];
		fRec10[1] = fRec10[0];
		fRec2[1] = fRec2[0];
		fRec3[1] = fRec3[0];
		fRec4[1] = fRec4[0];
		fRec5[1] = fRec5[0];
		fRec6[1] = fRec6[0];
		fVec2[1] = fVec2[0];
		fRec11[1] = fRec11[0];
	}
#undef fHslider0
#undef fHslider1
#undef fEntry0
}

void __rt_func Dsp::compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->compute(count, input0, output0);
}


void Dsp::connect(uint32_t port,void* data)
{
	switch ((PortIndex)port)
	{
	case DEPTH: 
		fHslider1_ = (float*)data; // , 1e+01, 0.0, 1e+01, 0.01 
		break;
	case SPEED: 
		fHslider0_ = (float*)data; // , 2.0, 0.0, 1e+01, 0.01 
		break;
	case REGEN: 
		fEntry0_ = (float*)data; // , 0.0, 0.0, 2.0, 1.0 
		break;
	default:
		break;
	}
}

void Dsp::connect_static(uint32_t port,void* data, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->connect(port, data);
}


PluginLV2 *plugin() {
	return new Dsp();
}

void Dsp::del_instance(PluginLV2 *p)
{
	delete static_cast<Dsp*>(p);
}

/*
typedef enum
{
   DEPTH, 
   REGEN, 
   SPEED, 
} PortIndex;
*/

} // end namespace unfazed
