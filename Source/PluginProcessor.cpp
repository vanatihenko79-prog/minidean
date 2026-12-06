#include "PluginProcessor.h"
#include "PluginEditor.h"

// ---------------------------------------------------------------- presets
namespace
{
    const char* kIds[14] = { "wave", "mix", "detune", "sub", "cutoff", "res", "drive",
                             "envamt", "glide", "attack", "decay", "release", "volume", "mono" };

    struct Preset { const char* name; float v[14]; };

    //                       wave mix  det   sub   cutoff res   drive env   glide atk    dec   rel   vol   mono
    const Preset kPresets[] = {
        { "Init",            { 0, .5f, .20f, .30f, 2000, .20f, .30f, .30f, 0.00f, .005f, .50f, .20f, .70f, 0 } },
        { "Screaming Lead",  { 0, .5f, .35f, .00f, 3500, .55f, .70f, .40f, 0.08f, .003f, .60f, .25f, .60f, 1 } },
        { "Distorted Bass",  { 0, .4f, .15f, .80f,  450, .30f, .90f, .50f, 0.03f, .002f, .25f, .12f, .70f, 1 } },
        { "Wall Pad",        { 0, .5f, .60f, .20f, 1800, .15f, .25f, .30f, 0.00f, .900f, 1.5f, 1.5f, .60f, 0 } },
        { "Brass Stab",      { 0, .5f, .30f, .20f,  700, .20f, .50f, .85f, 0.00f, .020f, .35f, .20f, .65f, 0 } },
        { "Siren",           { 1, .5f, .25f, .00f, 5000, .75f, .60f, .20f, 0.35f, .010f, 1.0f, .40f, .55f, 1 } },
        // ---- 100 weird ones: leads, bass, pads, stabs, sirens, plucks, acid, drones, harsh, chaos
        { "Kanye Scream", { 1, 0.645f, 0.389f, 0.057f, 2040, 0.596f, 0.85f, 0.333f, 0.041f, 0.0014f, 1.4729f, 0.287f, 0.537f, 1 } },
        { "Yeezus Throat", { 0, 0.355f, 0.684f, 0.02f, 5145, 0.426f, 0.915f, 0.444f, 0.122f, 0.005f, 0.9205f, 0.135f, 0.594f, 1 } },
        { "Ye Rage Saw", { 0, 0.414f, 0.222f, 0.128f, 2061, 0.354f, 0.876f, 0.569f, 0.237f, 0.0015f, 0.7458f, 0.175f, 0.574f, 1 } },
        { "Devil In Stadium", { 1, 0.415f, 0.217f, 0.085f, 4005, 0.769f, 0.838f, 0.527f, 0.232f, 0.0062f, 0.9383f, 0.268f, 0.589f, 1 } },
        { "Mike Dean Meltdown", { 0, 0.375f, 0.683f, 0.142f, 5885, 0.535f, 0.903f, 0.388f, 0.131f, 0.0032f, 0.8422f, 0.267f, 0.583f, 1 } },
        { "Tantrum Lead", { 0, 0.412f, 0.624f, 0.172f, 7232, 0.783f, 0.579f, 0.435f, 0.091f, 0.0019f, 1.407f, 0.235f, 0.548f, 1 } },
        { "Angry Wasp", { 0, 0.615f, 0.457f, 0.141f, 5970, 0.7f, 0.946f, 0.57f, 0.139f, 0.0082f, 0.4239f, 0.27f, 0.513f, 1 } },
        { "Chrome Banshee", { 0, 0.576f, 0.257f, 0.133f, 2108, 0.753f, 0.666f, 0.435f, 0.088f, 0.0047f, 1.0496f, 0.297f, 0.56f, 1 } },
        { "Cathedral Of Bees", { 0, 0.38f, 0.598f, 0.157f, 3155, 0.526f, 0.838f, 0.333f, 0.246f, 0.0073f, 1.2886f, 0.365f, 0.589f, 1 } },
        { "Burning Choir", { 1, 0.559f, 0.404f, 0.104f, 7241, 0.43f, 0.941f, 0.361f, 0.045f, 0.0013f, 0.6502f, 0.105f, 0.582f, 1 } },
        { "Bunker Gut", { 2, 0.57f, 0.284f, 0.611f, 536, 0.22f, 0.837f, 0.631f, 0.089f, 0.0015f, 0.1105f, 0.14f, 0.699f, 1 } },
        { "Toxic Subway", { 2, 0.366f, 0.142f, 0.657f, 746, 0.311f, 0.856f, 0.408f, 0.016f, 0.0034f, 0.2295f, 0.099f, 0.664f, 1 } },
        { "Rotten Sub", { 1, 0.506f, 0.233f, 0.676f, 537, 0.135f, 0.784f, 0.528f, 0.087f, 0.002f, 0.1718f, 0.235f, 0.624f, 1 } },
        { "Elephant Fart", { 1, 0.505f, 0.242f, 0.739f, 283, 0.192f, 0.648f, 0.583f, 0.067f, 0.0014f, 0.2119f, 0.12f, 0.63f, 1 } },
        { "Garage Earthquake", { 0, 0.315f, 0.253f, 0.791f, 460, 0.454f, 0.687f, 0.465f, 0.067f, 0.0023f, 0.2883f, 0.217f, 0.582f, 1 } },
        { "Concrete Lung", { 2, 0.284f, 0.06f, 0.699f, 411, 0.444f, 0.877f, 0.662f, 0.067f, 0.0016f, 0.3691f, 0.249f, 0.646f, 1 } },
        { "Basement Demon", { 2, 0.351f, 0.053f, 0.986f, 318, 0.382f, 0.735f, 0.551f, 0.085f, 0.0032f, 0.431f, 0.199f, 0.641f, 1 } },
        { "Dirty Diesel", { 1, 0.231f, 0.05f, 0.851f, 209, 0.244f, 0.782f, 0.415f, 0.042f, 0.0029f, 0.1068f, 0.294f, 0.692f, 1 } },
        { "Gopnik Bass", { 0, 0.31f, 0.267f, 0.917f, 176, 0.228f, 0.96f, 0.448f, 0.069f, 0.0049f, 0.4188f, 0.289f, 0.689f, 1 } },
        { "Cracked Woofer", { 0, 0.44f, 0.274f, 0.679f, 188, 0.112f, 0.806f, 0.571f, 0.03f, 0.0023f, 0.134f, 0.093f, 0.584f, 1 } },
        { "Dead Mall Sky", { 2, 0.594f, 0.42f, 0.38f, 642, 0.378f, 0.464f, 0.454f, 0, 1.1318f, 1.0827f, 2.692f, 0.528f, 0 } },
        { "Ghost Choir 3AM", { 0, 0.598f, 0.446f, 0.159f, 2673, 0.215f, 0.303f, 0.316f, 0, 1.293f, 2.9646f, 2.947f, 0.537f, 0 } },
        { "Funeral Sunrise", { 0, 0.41f, 0.636f, 0.195f, 3164, 0.255f, 0.443f, 0.261f, 0, 0.537f, 1.5005f, 0.896f, 0.568f, 0 } },
        { "Wet Cathedral", { 0, 0.54f, 0.495f, 0.04f, 3109, 0.077f, 0.143f, 0.24f, 0, 0.4276f, 1.2258f, 1.563f, 0.599f, 0 } },
        { "Soviet Lullaby", { 2, 0.595f, 0.772f, 0.084f, 2385, 0.245f, 0.41f, 0.428f, 0, 1.4955f, 1.2473f, 2.235f, 0.575f, 0 } },
        { "Foggy Opera", { 0, 0.533f, 0.841f, 0.32f, 921, 0.295f, 0.273f, 0.377f, 0, 1.1605f, 1.2899f, 1.222f, 0.598f, 0 } },
        { "Ice Hotel", { 2, 0.5f, 0.484f, 0.159f, 2577, 0.189f, 0.328f, 0.378f, 0, 0.4142f, 1.7387f, 0.866f, 0.592f, 0 } },
        { "Cry In Elevator", { 0, 0.578f, 0.745f, 0.164f, 775, 0.074f, 0.448f, 0.325f, 0, 1.0043f, 1.2914f, 1.571f, 0.533f, 0 } },
        { "Heaven Is Buffering", { 2, 0.585f, 0.595f, 0.367f, 858, 0.062f, 0.381f, 0.302f, 0, 1.5439f, 1.8087f, 1.763f, 0.574f, 0 } },
        { "Lost Signal Angels", { 0, 0.51f, 0.524f, 0.338f, 1392, 0.387f, 0.163f, 0.468f, 0, 0.6628f, 1.7169f, 1.991f, 0.53f, 0 } },
        { "Brass Slap", { 1, 0.449f, 0.295f, 0.171f, 1053, 0.215f, 0.759f, 0.768f, 0, 0.0186f, 0.2439f, 0.197f, 0.577f, 0 } },
        { "Boss Entrance", { 0, 0.527f, 0.151f, 0.173f, 937, 0.354f, 0.791f, 0.971f, 0, 0.005f, 0.3777f, 0.187f, 0.588f, 0 } },
        { "Cop Car Horn", { 0, 0.492f, 0.263f, 0.185f, 748, 0.239f, 0.422f, 0.627f, 0, 0.0071f, 0.2223f, 0.341f, 0.631f, 0 } },
        { "Dumb Orchestra", { 0, 0.475f, 0.294f, 0.173f, 435, 0.215f, 0.568f, 0.765f, 0, 0.0184f, 0.4083f, 0.157f, 0.648f, 0 } },
        { "Slam Dunk Hit", { 1, 0.444f, 0.19f, 0.14f, 539, 0.295f, 0.497f, 0.759f, 0, 0.0089f, 0.3116f, 0.348f, 0.623f, 0 } },
        { "Rusty Trumpet", { 0, 0.553f, 0.434f, 0.083f, 1009, 0.26f, 0.534f, 0.616f, 0, 0.0074f, 0.4508f, 0.276f, 0.604f, 0 } },
        { "Evil Fanfare", { 1, 0.482f, 0.489f, 0.055f, 546, 0.161f, 0.58f, 0.652f, 0, 0.0142f, 0.1524f, 0.11f, 0.637f, 0 } },
        { "Tuba Gone Wrong", { 1, 0.423f, 0.473f, 0.131f, 586, 0.349f, 0.677f, 0.878f, 0, 0.0134f, 0.3345f, 0.167f, 0.561f, 0 } },
        { "Mafia Doorbell", { 0, 0.49f, 0.493f, 0.274f, 1001, 0.217f, 0.492f, 0.774f, 0, 0.0138f, 0.1861f, 0.3f, 0.637f, 0 } },
        { "Cheap Casino", { 0, 0.465f, 0.407f, 0.156f, 736, 0.129f, 0.504f, 0.757f, 0, 0.007f, 0.3812f, 0.315f, 0.625f, 0 } },
        { "Air Raid Karaoke", { 0, 0.367f, 0.295f, 0.076f, 4235, 0.818f, 0.769f, 0.265f, 0.37f, 0.0051f, 0.8927f, 0.657f, 0.546f, 1 } },
        { "UFO Landing Fail", { 1, 0.47f, 0.303f, 0.067f, 4403, 0.805f, 0.422f, 0.017f, 0.567f, 0.0135f, 2.3849f, 0.47f, 0.413f, 1 } },
        { "Alarm Clock From Hell", { 0, 0.495f, 0.379f, 0.056f, 5512, 0.847f, 0.41f, 0.349f, 0.263f, 0.0277f, 2.2956f, 0.982f, 0.507f, 1 } },
        { "Dolphin Hacker", { 0, 0.427f, 0.229f, 0.091f, 9364, 0.623f, 0.751f, 0.25f, 0.367f, 0.0133f, 1.182f, 0.7f, 0.442f, 1 } },
        { "Laser Pigeon", { 0, 0.528f, 0.5f, 0.082f, 4972, 0.674f, 0.696f, 0.21f, 0.627f, 0.0226f, 2.141f, 0.45f, 0.452f, 1 } },
        { "Robot Crying", { 1, 0.618f, 0.191f, 0.003f, 11147, 0.827f, 0.689f, 0.076f, 0.604f, 0.0246f, 0.693f, 0.209f, 0.47f, 1 } },
        { "Fax Machine Opera", { 0, 0.43f, 0.466f, 0.067f, 4587, 0.916f, 0.614f, 0.134f, 0.254f, 0.0067f, 1.1178f, 0.886f, 0.476f, 1 } },
        { "Dial Up Prayer", { 0, 0.601f, 0.408f, 0.031f, 10085, 0.606f, 0.695f, 0.223f, 0.262f, 0.0099f, 0.7693f, 0.822f, 0.49f, 1 } },
        { "Space Ambulance", { 0, 0.532f, 0.519f, 0.057f, 4152, 0.847f, 0.632f, 0.036f, 0.732f, 0.0122f, 0.9294f, 0.902f, 0.43f, 1 } },
        { "Screaming Toaster", { 0, 0.619f, 0.245f, 0.085f, 6278, 0.884f, 0.64f, 0.365f, 0.752f, 0.0074f, 0.7829f, 0.217f, 0.412f, 1 } },
        { "Rubber Kalinka", { 1, 0.471f, 0.563f, 0.23f, 365, 0.419f, 0.455f, 0.933f, 0, 0.0038f, 0.1499f, 0.208f, 0.673f, 0 } },
        { "Glass Spoon", { 0, 0.449f, 0.414f, 0.378f, 409, 0.338f, 0.422f, 0.973f, 0, 0.0039f, 0.1022f, 0.246f, 0.604f, 0 } },
        { "Wet Marimba", { 2, 0.57f, 0.185f, 0.094f, 1225, 0.483f, 0.404f, 0.704f, 0, 0.0025f, 0.2029f, 0.187f, 0.627f, 0 } },
        { "Fridge Harp", { 1, 0.55f, 0.221f, 0.043f, 487, 0.429f, 0.375f, 0.786f, 0, 0.0016f, 0.072f, 0.233f, 0.692f, 0 } },
        { "Tin Can Koto", { 1, 0.549f, 0.345f, 0.184f, 623, 0.492f, 0.186f, 0.604f, 0, 0.0011f, 0.1029f, 0.11f, 0.586f, 0 } },
        { "Rain Pebbles", { 2, 0.333f, 0.509f, 0.206f, 1137, 0.544f, 0.346f, 0.844f, 0, 0.0022f, 0.1442f, 0.106f, 0.699f, 0 } },
        { "Broken Music Box", { 2, 0.613f, 0.49f, 0.204f, 991, 0.26f, 0.455f, 0.893f, 0, 0.0035f, 0.1702f, 0.179f, 0.688f, 0 } },
        { "Bubble Pop", { 1, 0.331f, 0.114f, 0.084f, 1305, 0.326f, 0.365f, 0.941f, 0, 0.0015f, 0.1519f, 0.066f, 0.643f, 0 } },
        { "Crispy Pluck", { 2, 0.612f, 0.569f, 0.302f, 977, 0.518f, 0.221f, 0.828f, 0, 0.0029f, 0.0985f, 0.164f, 0.584f, 0 } },
        { "Plastic Bell", { 0, 0.324f, 0.437f, 0.388f, 514, 0.534f, 0.412f, 0.663f, 0, 0.0027f, 0.1002f, 0.262f, 0.697f, 0 } },
        { "Squelch Goblin", { 0, 0.194f, 0.119f, 0.196f, 228, 0.923f, 0.84f, 0.802f, 0.128f, 0.002f, 0.3877f, 0.116f, 0.527f, 1 } },
        { "Acid Borsch", { 1, 0.293f, 0.11f, 0.232f, 312, 0.885f, 0.515f, 0.824f, 0.073f, 0.0012f, 0.3061f, 0.081f, 0.482f, 1 } },
        { "303 Gone Mad", { 0, 0.025f, 0.056f, 0.148f, 367, 0.889f, 0.553f, 0.886f, 0.15f, 0.0014f, 0.1553f, 0.097f, 0.525f, 1 } },
        { "Rubber Frog", { 0, 0.223f, 0.15f, 0.18f, 684, 0.925f, 0.559f, 0.999f, 0.136f, 0.0019f, 0.3847f, 0.122f, 0.525f, 1 } },
        { "Toxic Squeak", { 1, 0.068f, 0.046f, 0.024f, 531, 0.894f, 0.846f, 0.939f, 0.129f, 0.001f, 0.1972f, 0.055f, 0.474f, 1 } },
        { "Drippy Tap", { 1, 0.332f, 0.037f, 0.026f, 158, 0.754f, 0.521f, 0.687f, 0.126f, 0.002f, 0.3448f, 0.104f, 0.495f, 1 } },
        { "Liquid Rave", { 0, 0.16f, 0.058f, 0.139f, 241, 0.834f, 0.504f, 0.81f, 0.139f, 0.0019f, 0.2688f, 0.093f, 0.475f, 1 } },
        { "Angry Hamster", { 0, 0.307f, 0.085f, 0.142f, 258, 0.884f, 0.478f, 0.658f, 0.072f, 0.0015f, 0.3806f, 0.068f, 0.519f, 1 } },
        { "Slime Time", { 0, 0.002f, 0.028f, 0.014f, 344, 0.928f, 0.512f, 0.89f, 0.118f, 0.0011f, 0.3165f, 0.064f, 0.492f, 1 } },
        { "Acid Babushka", { 0, 0.003f, 0.011f, 0.006f, 603, 0.846f, 0.425f, 0.925f, 0.052f, 0.0011f, 0.3704f, 0.13f, 0.452f, 1 } },
        { "Nuclear Fridge", { 2, 0.591f, 0.817f, 0.699f, 208, 0.578f, 0.783f, 0.367f, 0.277f, 1.7082f, 2.467f, 1.689f, 0.472f, 0 } },
        { "Hive Mind", { 0, 0.503f, 0.818f, 0.57f, 354, 0.288f, 0.761f, 0.393f, 0.002f, 1.1654f, 2.2989f, 2.343f, 0.454f, 0 } },
        { "Black Hole Hum", { 2, 0.444f, 0.912f, 0.231f, 151, 0.581f, 0.419f, 0.295f, 0.163f, 1.3223f, 2.8008f, 2.069f, 0.532f, 0 } },
        { "Bowed Concrete", { 2, 0.412f, 0.677f, 0.506f, 125, 0.609f, 0.771f, 0.149f, 0.21f, 1.8085f, 2.0434f, 2.255f, 0.501f, 0 } },
        { "Haunted Transformer", { 2, 0.421f, 0.766f, 0.509f, 200, 0.549f, 0.462f, 0.407f, 0.294f, 1.5878f, 2.3114f, 1.894f, 0.46f, 0 } },
        { "Tractor Choir", { 2, 0.468f, 0.955f, 0.489f, 140, 0.692f, 0.324f, 0.132f, 0.176f, 1.6677f, 2.4412f, 1.771f, 0.489f, 0 } },
        { "Sleeping Giant", { 0, 0.585f, 0.989f, 0.224f, 162, 0.697f, 0.683f, 0.278f, 0.098f, 1.51f, 2.3025f, 1.876f, 0.483f, 0 } },
        { "Industrial Whale", { 0, 0.42f, 0.901f, 0.652f, 459, 0.497f, 0.49f, 0.101f, 0.029f, 1.4784f, 2.5829f, 2.231f, 0.494f, 0 } },
        { "Slow Earthquake", { 0, 0.543f, 0.92f, 0.309f, 422, 0.552f, 0.604f, 0.538f, 0.295f, 1.7897f, 2.4721f, 1.533f, 0.514f, 0 } },
        { "Moaning Wall", { 0, 0.436f, 0.858f, 0.232f, 629, 0.504f, 0.786f, 0.49f, 0.133f, 0.9619f, 2.0142f, 1.95f, 0.512f, 0 } },
        { "Chainsaw Angel", { 1, 0.697f, 0.763f, 0.418f, 2262, 0.829f, 0.86f, 0.687f, 0.155f, 0.0043f, 0.2272f, 0.276f, 0.419f, 0 } },
        { "Static Tantrum", { 1, 0.59f, 0.984f, 0.338f, 8402, 0.713f, 0.954f, 0.665f, 0.156f, 0.0032f, 0.9504f, 0.198f, 0.372f, 1 } },
        { "Broken Speaker", { 1, 0.664f, 0.905f, 0.451f, 2473, 0.806f, 0.969f, 0.586f, 0.053f, 0.0035f, 0.5015f, 0.492f, 0.421f, 1 } },
        { "Glitch Grinder", { 1, 0.473f, 0.939f, 0.262f, 1557, 0.801f, 0.915f, 0.237f, 0.138f, 0.0014f, 0.9226f, 0.279f, 0.44f, 1 } },
        { "Meat Grinder", { 0, 0.376f, 0.703f, 0.175f, 7073, 0.805f, 0.865f, 0.716f, 0.155f, 0.0049f, 0.4597f, 0.2f, 0.392f, 1 } },
        { "Rusty Gate", { 2, 0.429f, 0.975f, 0.078f, 8327, 0.912f, 0.933f, 0.075f, 0.026f, 0.0024f, 0.8711f, 0.112f, 0.445f, 1 } },
        { "Blender Opera", { 2, 0.366f, 0.627f, 0.122f, 3174, 0.832f, 0.99f, 0.769f, 0.1f, 0.0043f, 0.1894f, 0.072f, 0.357f, 0 } },
        { "Cheap Radio War", { 0, 0.664f, 0.828f, 0.049f, 2104, 0.775f, 0.983f, 0.42f, 0.016f, 0.0017f, 0.9334f, 0.355f, 0.351f, 1 } },
        { "Shredded Fax", { 1, 0.687f, 0.896f, 0.188f, 2495, 0.747f, 0.904f, 0.748f, 0.095f, 0.0039f, 0.3458f, 0.126f, 0.37f, 0 } },
        { "Digital Rot", { 2, 0.612f, 0.902f, 0.146f, 3189, 0.625f, 0.851f, 0.224f, 0.042f, 0.0076f, 0.3118f, 0.222f, 0.448f, 1 } },
        { "Why Not", { 2, 0.105f, 0.3f, 0.768f, 8514, 0.64f, 0.14f, 0.896f, 0.192f, 0.0065f, 2.0948f, 1.314f, 0.352f, 1 } },
        { "Oops", { 0, 0.289f, 0.434f, 0.281f, 5170, 0.444f, 0.233f, 0.989f, 0.098f, 0.0076f, 1.4993f, 0.929f, 0.476f, 0 } },
        { "Wrong Button", { 1, 0.7f, 0.532f, 0.718f, 478, 0.329f, 0.542f, 0.647f, 0.199f, 0.182f, 0.9611f, 0.222f, 0.459f, 1 } },
        { "Dog Whistle Saint", { 1, 0.543f, 0.411f, 0.934f, 614, 0.183f, 0.938f, 0.516f, 0.116f, 0.0071f, 0.5175f, 1.46f, 0.505f, 1 } },
        { "Cursed Preset", { 1, 0.252f, 0.791f, 0.335f, 11641, 0.561f, 0.482f, 0.993f, 0.141f, 0.0113f, 0.5017f, 1.26f, 0.505f, 1 } },
        { "Do Not Play", { 0, 0.849f, 0.398f, 0.168f, 6275, 0.701f, 0.586f, 0.232f, 0.163f, 0.0045f, 0.5706f, 1.12f, 0.469f, 1 } },
        { "Neighbours Hate This", { 0, 0.512f, 0.991f, 0.368f, 6423, 0.728f, 0.581f, 0.968f, 0.47f, 0.0364f, 1.8473f, 0.614f, 0.438f, 1 } },
        { "Chaos Goblin", { 0, 0.218f, 0.579f, 0.225f, 207, 0.522f, 0.201f, 0.521f, 0.225f, 0.0081f, 0.2295f, 2.999f, 0.512f, 0 } },
        { "Pure Madness", { 0, 0.827f, 0.456f, 0.72f, 1095, 0.681f, 0.162f, 0.255f, 0.308f, 0.4881f, 2.2275f, 1.807f, 0.471f, 0 } },
        { "Bad Idea 2.0", { 1, 0.66f, 0.542f, 0.387f, 6878, 0.219f, 0.62f, 0.848f, 0.047f, 0.0012f, 0.3982f, 0.88f, 0.392f, 0 } },
    };
    constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
}

juce::StringArray SynthProcessor::presetNames()
{
    juce::StringArray s;
    for (auto& pr : kPresets) s.add (pr.name);
    return s;
}

// ---------------------------------------------------------------- params
juce::AudioProcessorValueTreeState::ParameterLayout SynthProcessor::createLayout()
{
    using namespace juce;
    using NR = NormalisableRange<float>;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto f = [&] (const char* id, const char* name, NR r, float def)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def));
    };

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Wave",
                                                   StringArray { "Saw", "Square", "Tri" }, 0));
    f ("mix",     "Mix",     NR (0.f, 1.f), 0.5f);
    f ("detune",  "Detune",  NR (0.f, 1.f), 0.2f);
    f ("sub",     "Sub",     NR (0.f, 1.f), 0.3f);
    f ("cutoff",  "Cutoff",  NR (40.f, 16000.f, 0.f, 0.3f), 2000.f);
    f ("res",     "Reso",    NR (0.f, 1.f), 0.2f);
    f ("drive",   "Drive",   NR (0.f, 1.f), 0.3f);
    f ("envamt",  "Env",     NR (0.f, 1.f), 0.3f);
    f ("glide",   "Glide",   NR (0.f, 1.f, 0.f, 0.4f), 0.f);
    f ("attack",  "Attack",  NR (0.001f, 2.f, 0.f, 0.3f), 0.005f);
    f ("decay",   "Decay",   NR (0.02f, 3.f, 0.f, 0.4f), 0.5f);
    f ("release", "Release", NR (0.01f, 3.f, 0.f, 0.4f), 0.2f);
    f ("volume",  "Volume",  NR (0.f, 1.f), 0.7f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "mono", 1 }, "Mono", false));
    return l;
}

SynthProcessor::SynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

// ---------------------------------------------------------------- programs
int SynthProcessor::getNumPrograms() { return kNumPresets; }

const juce::String SynthProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, kNumPresets) ? kPresets[i].name : juce::String();
}

void SynthProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
    currentProgram = index;
    for (int i = 0; i < 14; ++i)
        if (auto* prm = apvts.getParameter (kIds[i]))
            prm->setValueNotifyingHost (prm->convertTo0to1 (kPresets[index].v[i]));
}

// ---------------------------------------------------------------- audio
void SynthProcessor::prepareToPlay (double rate, int)
{
    sr = rate;
    for (auto& v : voices)
    {
        v.ampEnv.setSampleRate (rate);
        v.fltEnv.setSampleRate (rate);
        v.ampEnv.reset(); v.fltEnv.reset(); v.filt.reset();
        v.gated = false;
    }
    monoStack.clear();
}

void SynthProcessor::readParams()
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    p.wave   = (int) g ("wave");
    p.mix    = g ("mix");     p.detune = g ("detune"); p.sub    = g ("sub");
    p.cutoff = g ("cutoff");  p.res    = g ("res");    p.drive  = g ("drive");
    p.envAmt = g ("envamt");  p.glide  = g ("glide");  p.attack = g ("attack");
    p.decay  = g ("decay");   p.release = g ("release"); p.vol  = g ("volume");
    p.mono   = g ("mono") > 0.5f;

    const float cents = p.detune * 50.0f;
    det1 = std::exp2 (-0.5f * cents / 1200.0f);
    det2 = std::exp2 ( 0.5f * cents / 1200.0f);
    glideCoef = p.glide < 0.002f ? 1.0f : 1.0f - std::exp (-1.0f / (p.glide * (float) sr));
}

static float mtof (int n) { return 440.0f * std::exp2 (((float) n - 69.0f) / 12.0f); }

void SynthProcessor::noteOn (int note, float velocity)
{
    const float vel = 0.4f + 0.6f * velocity;

    if (p.mono)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);

        const bool legato = v.gated;
        v.note = note; v.target = mtof (note); v.vel = vel;
        if (! v.isActive()) v.freq = v.target;
        if (! legato) { v.ampEnv.noteOn(); v.fltEnv.noteOn(); }
        v.gated = true;
        return;
    }

    Voice* free = nullptr;
    for (auto& v : voices) if (! v.isActive()) { free = &v; break; }
    if (free == nullptr) { free = &voices[(size_t) stealIdx]; stealIdx = (stealIdx + 1) % numVoices; }

    free->note = note; free->target = free->freq = mtof (note); free->vel = vel;
    free->ampEnv.noteOn(); free->fltEnv.noteOn();
    free->gated = true;
}

void SynthProcessor::noteOff (int note)
{
    if (p.mono)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (monoStack.empty())
        {
            v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false;
        }
        else
        {
            v.note = monoStack.back();
            v.target = mtof (v.note);
        }
        return;
    }

    for (auto& v : voices)
        if (v.gated && v.note == note)
        {
            v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false;
        }
}

void SynthProcessor::allOff()
{
    monoStack.clear();
    for (auto& v : voices)
        if (v.gated) { v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false; }
}

void SynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())                          noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())                    noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) allOff();
}

void SynthProcessor::renderRange (float* out, int start, int end)
{
    for (int i = start; i < end; ++i)
    {
        float sum = 0.0f;
        for (auto& v : voices)
            if (v.isActive())
                sum += v.render (p, (float) sr, glideCoef, det1, det2);

        out[i] = std::tanh (sum * p.vol * 2.0f);
    }
}

void SynthProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buf.clear();
    readParams();

    if (p.mono != lastMono) { allOff(); lastMono = p.mono; }

    for (auto& v : voices)
    {
        v.ampEnv.setParameters ({ p.attack, 0.01f, 1.0f, p.release });
        v.fltEnv.setParameters ({ p.attack, p.decay, 0.0f, p.release });
    }

    const int n = buf.getNumSamples();
    float* out = buf.getWritePointer (0);
    int pos = 0;

    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        renderRange (out, pos, t);
        pos = t;
        handleMidi (meta.getMessage());
    }
    renderRange (out, pos, n);

    for (int ch = 1; ch < buf.getNumChannels(); ++ch)
        buf.copyFrom (ch, 0, out, n);
}

// ---------------------------------------------------------------- state / editor
void SynthProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void SynthProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SynthProcessor::createEditor() { return new SynthEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthProcessor(); }
