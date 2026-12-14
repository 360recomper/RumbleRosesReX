#pragma once
#include "live.h"

namespace rrxx::subdivision {
struct Fingerprint {
  uint64_t vertices, indices;
  uint32_t vertexCount, indexCount;
  bool operator==(const Fingerprint &) const = default;
};

// XXH3 of the complete host stream and the little-endian strip including
// restarts.
inline constexpr Fingerprint approved[] = {
    {0x7aed0f163c6a7fc5ULL, 0x2415503ec4e79ce0ULL, 512, 1140},
    {0xbc3a4748d35f855aULL, 0xb293e60bf4e3935dULL, 512, 1231},
    {0xc0cf50a8493ca829ULL, 0xf5b508bd18b32316ULL, 512, 1123},
    {0xad507a4acfe69e67ULL, 0xfb487d415e397ad7ULL, 213, 421},
    {0xcebf764f87e6436aULL, 0x118f55b362dfca30ULL, 116, 264},
    {0x53877ee630703054ULL, 0xc1e5363333b0292cULL, 478, 1185},
    {0x25781c1ee19f3cb3ULL, 0xce35e514b364eb76ULL, 466, 1084},
    {0x07749fa7b4e0eec1ULL, 0x5c61aa266de6d818ULL, 489, 1203},
    {0x8765654a83bac3caULL, 0x9a85bb874eac382dULL, 478, 1203},
    {0xd59efb070d75fbd1ULL, 0x7ea8feec0eb38e58ULL, 466, 1117},
    {0x33462939bab60bcbULL, 0xf536683411112edbULL, 489, 1209},
    {0x448f3fded2575538ULL, 0x3b406fa3df66b21fULL, 318, 727},
    {0xb66151ced72499afULL, 0x916e50a41c552a38ULL, 318, 709},
    {0x2654af5f54d9d8fdULL, 0x33ee032e7110750fULL, 398, 922},
    {0xe4b1ad494cd6c80aULL, 0xec56c5b29553c429ULL, 178, 377},
    {0x9dbc8c57d3dde70bULL, 0x5ed0717909646fa5ULL, 512, 1257},
    {0x85170bdb69a13007ULL, 0x0dc1983be3d2fdcfULL, 512, 1120},
    {0xf0afdea9332ecc51ULL, 0x595d9b47bdbe0551ULL, 512, 1228},
    {0x13dd0d57a24bd81eULL, 0xbb4fc16be280357aULL, 507, 1001},
    {0xe9edb22586b60210ULL, 0xe80c6ab437459830ULL, 270, 481},
    {0xc206135f0674cf43ULL, 0xcf9f5e6f1cee97e4ULL, 398, 916},
    {0xf4ed8f2fdf5df8dfULL, 0xf28886b52b66dd32ULL, 178, 383},
    {0x59971e9b80ed7855ULL, 0xfb08cce0b8f074a5ULL, 512, 1248},
};

struct Piece {
  Fingerprint mesh;
  Layer layer;
  uint64_t color, preview;
};
inline constexpr uint64_t skinPS = 0xD523B0923EC157A5ULL,
                          previewPS = 0x3B1CD04D4FEC1B2AULL;
inline constexpr uint64_t cowPS = 0x4F4878DAA56E2143ULL;
// clang-format off
inline constexpr Piece additional[] = {
    // Red
    {{0xb39834f4f69cc468ULL, 0xfa0aef5777fd4c47ULL, 216, 351}, Layer::Clothing, skinPS, previewPS},
    {{0x9f46dc3dff549f95ULL, 0x095940dd852629efULL, 512, 701}, Layer::Clothing, skinPS, previewPS},
    {{0x4a3665a85c6603cdULL, 0x5f1dad5429e70573ULL, 200, 272}, Layer::Clothing, skinPS, previewPS},
    {{0x6513f53785784ef5ULL, 0x4d340a1045bbac3bULL, 87, 228}, Layer::Clothing, skinPS, previewPS},
    {{0xd26a030a409b7d7fULL, 0xa1c5a5b3cc858618ULL, 87, 216}, Layer::Clothing, skinPS, previewPS},
    {{0xb394ff7a72ed7520ULL, 0x1c6d61abcc84f1b0ULL, 189, 411}, Layer::Clothing, skinPS, previewPS},
    {{0x0b77989d170dfd00ULL, 0xc56e9a6bc8eca80bULL, 189, 396}, Layer::Clothing, skinPS, previewPS},
    {{0x260d00928ce45da4ULL, 0x6013cc8847743e2aULL, 368, 492}, Layer::Clothing, skinPS, previewPS},
    {{0xebedda0ac416e4d4ULL, 0x549e4293611bc6d3ULL, 396, 764}, Layer::Clothing, skinPS, previewPS},
    {{0xa90d827f890efa5bULL, 0x09aac0cfe6eaf5cbULL, 406, 699}, Layer::Clothing, skinPS, previewPS},
    {{0xef8bc03a1cb88845ULL, 0x7ad7174bf275c592ULL, 512, 673}, Layer::Clothing, skinPS, previewPS},
    {{0xa8c71567b00c75f9ULL, 0xcbcf1f5e8a2fe9fdULL, 503, 1141}, Layer::Clothing, skinPS, previewPS},
    {{0x997e1b65553622f7ULL, 0x7a7f57cbcfe75ebaULL, 502, 1139}, Layer::Clothing, skinPS, previewPS},
    {{0x886446fbcd23f641ULL, 0xfb018a0fe9084ef0ULL, 150, 331}, Layer::Clothing, skinPS, previewPS},
    {{0x3650160075d0b11eULL, 0x93e061d2dd8cb28aULL, 150, 325}, Layer::Clothing, skinPS, previewPS},
    {{0xca6aec2c5d209194ULL, 0xe4cf1e354f9c9f47ULL, 102, 166}, Layer::Clothing, skinPS, previewPS},
    {{0x289c452c87d66b5dULL, 0x67e5a102679871c1ULL, 102, 166}, Layer::Clothing, skinPS, previewPS},
    {{0x877cf6cfeb153c61ULL, 0x8035bb13a85f4379ULL, 54, 99}, Layer::Clothing, skinPS, previewPS},
    {{0xcf0110b38161eaf1ULL, 0xb111c190f2d1904eULL, 54, 99}, Layer::Clothing, skinPS, previewPS},
    {{0x17445eefdb65e1c5ULL, 0xf853bf2487c3f507ULL, 363, 832}, Layer::Clothing, skinPS, previewPS},
    {{0x6566b76ef28936cbULL, 0xb939b494fe8ddb35ULL, 363, 826}, Layer::Clothing, skinPS, previewPS},
    {{0x4f131ffa6b6596bfULL, 0xd12c394b841dee67ULL, 349, 777}, Layer::Clothing, skinPS, previewPS},
    {{0x867578abf09978c8ULL, 0xd6a6633119209cadULL, 349, 777}, Layer::Clothing, skinPS, previewPS},
    {{0x97286d416fe20d8cULL, 0xed089fd84db4721eULL, 69, 123}, Layer::Clothing, skinPS, previewPS},
    {{0xc0b52c4b99c37988ULL, 0x5a77b29f55e3c4f0ULL, 69, 120}, Layer::Clothing, skinPS, previewPS},
    // Dixie
    {{0x467d951188a891c0ULL, 0x17fc42738cc71ad8ULL, 441, 943}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xc7074a616978efefULL, 0x3dd9169eff8a1352ULL, 500, 1089}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x4509c990ba536546ULL, 0x2aa8431e935e40f7ULL, 144, 298}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xb964d935da99da51ULL, 0x7844ff16d38861a6ULL, 325, 733}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x0ad38f111b769585ULL, 0x884d04f0d0b662a2ULL, 325, 727}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xba2a5c5fa4db5f69ULL, 0x41d00123f9de2077ULL, 334, 661}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xfa3b69d914e7bd7dULL, 0x4e3a414579ce414aULL, 334, 649}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x6ff13dae84bd1a73ULL, 0x7fa987577d4ef479ULL, 220, 434}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x433e00e9c1e468a7ULL, 0x92c7aa49a8196384ULL, 512, 1274}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x8f029a952f6f2324ULL, 0xbe30d6e505419a4cULL, 512, 1294}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x2c4ca935d30af2ecULL, 0xb5330114d355fcf3ULL, 165, 361}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x273d07a4f009c36cULL, 0x5db802eccf3f9841ULL, 512, 1304}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xaa03eae767c44af1ULL, 0x6fee9139098bb51eULL, 98, 206}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x9825f70908c61261ULL, 0x09de8406689d245fULL, 138, 214}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xca799fe5ba70484fULL, 0xa4fd45d0cbebc833ULL, 372, 547}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xd862403768d205bfULL, 0x9c9f0f90529a3efaULL, 441, 946}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x727c0588b2fa3170ULL, 0xdf7619d6db7421dbULL, 512, 1131}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x1a4dded9400b64a9ULL, 0x1f4f7562af0fd4a8ULL, 362, 719}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x5c370978fd067210ULL, 0xad9314ae8d3814aeULL, 512, 1146}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xb832df8ac8b66dafULL, 0x1ebf98e88e67fd84ULL, 354, 702}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x6c7c000f41147472ULL, 0x0ccf91cc6e964c95ULL, 108, 141}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xcd474e60956f226eULL, 0x34b5018df66a7aaeULL, 16, 23}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x8ea65e027732f06cULL, 0x1bd6ddc393571cd2ULL, 108, 147}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xd6f7166847e5bf0eULL, 0x5ec2c2a71ea892a9ULL, 16, 23}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x00ecc9465906dc18ULL, 0x829730105aaaef06ULL, 212, 281}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xf827681cddbb971aULL, 0xd72e6105f0f91eadULL, 210, 278}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x8aaf68fc91d94b7fULL, 0x0c59fb07f647f638ULL, 476, 1192}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    // LockerBody
    {{0xa92281f7e2c1be41ULL, 0x7675363a7240f6f4ULL, 512, 1245}, Layer::Body, skinPS, previewPS},
    {{0xb3e566ed2cbaaef0ULL, 0x73f22ea1005388a5ULL, 512, 1114}, Layer::Body, skinPS, previewPS},
    {{0x530b50643d865470ULL, 0xeea8a017b458cf74ULL, 301, 664}, Layer::Body, skinPS, previewPS},
    {{0x38d7fd98d9f3c3ddULL, 0x1fa107456aa27639ULL, 87, 184}, Layer::Body, skinPS, previewPS},
    {{0x341933671383830fULL, 0x6a33da0c8a2fae21ULL, 507, 1179}, Layer::Body, skinPS, previewPS},
    {{0xe930bc3d06cd0f6cULL, 0xbb7149041783020fULL, 124, 256}, Layer::Body, skinPS, previewPS},
    {{0x92369fff1a7f9b4eULL, 0xcb64dc022558a5ebULL, 312, 728}, Layer::Body, skinPS, previewPS},
    {{0x359b59c8d89d977eULL, 0xbf3c9d6ab65e47c3ULL, 507, 1203}, Layer::Body, skinPS, previewPS},
    {{0x660322aff50af37fULL, 0x6699ab69a1b0e74cULL, 124, 265}, Layer::Body, skinPS, previewPS},
    {{0xeacafe07d4169f30ULL, 0x1440254c963556c7ULL, 312, 728}, Layer::Body, skinPS, previewPS},
    // LockerTrim
    {{0xd85202cfbf45e3f0ULL, 0x36ce8db31e1d62b1ULL, 320, 665}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x962d9ac1d5484785ULL, 0xa92217e1da753d2eULL, 320, 665}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x9e32d72af0ffe111ULL, 0x2fd8e22338dc6bccULL, 104, 201}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x9d8b21ce0c1318edULL, 0x326da10d7dbb95d4ULL, 104, 183}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0xb0e790eb9074cbbcULL, 0x9a069a77695c5b75ULL, 112, 177}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    {{0x8bd4cccabb423f56ULL, 0xee5aa1e59b0bad89ULL, 112, 174}, Layer::Clothing, cowPS, 0xBCB322011035E58AULL},
    // LockerCloth
    {{0xc8f126253ca1668aULL, 0xe78f49d3be331a5fULL, 122, 289}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xdd2cc0e6a8e36f0dULL, 0x791f71bcdf7935e5ULL, 208, 288}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x3213e94275a6a197ULL, 0xc18a118b661eb04dULL, 414, 800}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x9c726aa28f5f1e89ULL, 0x92e13b1cc7ab849cULL, 512, 1211}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x3444d69e2f4b08fdULL, 0x9344a33710ec8053ULL, 415, 998}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x0bc1ac1532c4b346ULL, 0x3cfbe54064c02d1cULL, 194, 398}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xf32188882ee484f5ULL, 0xb9cac0a2d3d4edf3ULL, 89, 149}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xa18db035a8cb5f72ULL, 0x4e680e0ab083c2caULL, 194, 413}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xf48ac232f1c24f47ULL, 0x0bb4ad13da3f7748ULL, 89, 143}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x086bd85cf94e96fdULL, 0xbabc48922ac6d274ULL, 426, 769}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x60f65608822e8b93ULL, 0xd4d0fd49d01a9ec5ULL, 30, 36}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x499615efd4f5c00bULL, 0xabd33ea636e33b20ULL, 426, 757}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xdddb97c9e9f63b59ULL, 0xc851998428ad6204ULL, 30, 39}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xcb5a7c3e4062a25aULL, 0x0ddf2e4b98fe999aULL, 236, 436}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x2737a7139faea11fULL, 0xdc089314c4fc81caULL, 236, 433}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x90b15c28da98f226ULL, 0x74e2623056c0682bULL, 512, 1028}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x1a2bb369f2655e65ULL, 0x5b24d8c44026319fULL, 370, 627}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x72493067c1d3e16dULL, 0xc8e7ab6eaf07cbb9ULL, 243, 451}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x558ba155c3e1f6e8ULL, 0x1bb9418840544038ULL, 512, 1040}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x9622c0b9e66b0eddULL, 0x30ddbc1f9ddc7a52ULL, 370, 630}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xe49c22cb54071df5ULL, 0x09d1e1cc22800623ULL, 243, 451}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x5d22a1c139eb6676ULL, 0xde850d831842d302ULL, 182, 401}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xdf981ea0e7395d89ULL, 0x4d318bbf5a82ce24ULL, 183, 395}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xfb6f9bb1f3ae92c3ULL, 0x24c5d72fb3c6ed9cULL, 498, 1231}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x72e89d58cb4f5091ULL, 0x804341d8a61f3a96ULL, 498, 1228}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xc8d7ef402404482aULL, 0x62b970c1afffabeaULL, 242, 395}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0x2a29ef6c375dec46ULL, 0x7d626d549ee19357ULL, 454, 958}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
    {{0xaad4cbc229589b99ULL, 0x5264465af3fa3e72ULL, 253, 449}, Layer::Clothing, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL},
};
// clang-format on
} // namespace rrxx::subdivision
