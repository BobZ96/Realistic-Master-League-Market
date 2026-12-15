/* Synthetic demonstration model. Replace with your own calibrated parameters. */
#define V_B0 7.0f
#define V_POT 0.04f
#define V_GK 0.0f
#define V_DEF 0.0f
#define V_FWD 0.0f
#define V_RECEITA 0.2f
#define V_CLASSE 0.05f
#define V_POP 0.05f
#define V_RHO 0.0f
#define V_RHO_A 0.0f
static const float NOS_OVR[7]={50,55,60,65,70,75,80};
static const float K_OVR[8]={0.1f};
static const float NOS_IDADE[6]={18,21,24,27,30,33};
static const float K_IDADE[7]={0,0,0,0,-0.1f};
static const signed char POSC[13][26]={{0}};
static const unsigned char STARP[8][3]={
 {45,70,75},{50,74,78},{55,77,81},{60,80,84},
 {65,83,87},{70,86,90},{75,89,93},{80,92,96}};
