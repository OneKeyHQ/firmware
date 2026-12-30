// Checks that ECDSA signatures use the full-width RFC 6979 nonce.
//
// A biased or shortened nonce leaks the private key after a handful of
// signatures, while every signature still verifies. The only way to notice is
// to compare against known answers, on every way the signer can be called:
// Ethereum-style callers pass both pby and is_canonical, which the vectors in
// test_check.c do not cover.
//
// The expected values come from an independent RFC 6979 implementation, not
// from this library. "attempt" is the number of candidates is_canonical
// rejects before accepting one. This file only needs a C compiler:
//
//   make VALGRIND=0 tests/test_ecdsa_nonce && ./tests/test_ecdsa_nonce

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ecdsa.h"
#include "nist256p1.h"
#include "secp256k1.h"

typedef struct {
  const ecdsa_curve *curve;
  const char *priv_key;
  const char *digest;
  int attempt;
  const char *sig;
  uint8_t by;
} nonce_vector;

// clang-format off
static const nonce_vector VECTORS[] = {
    {&secp256k1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     0,
     "9ae6673eca576cf7d5a2342d62acbf7e7951d237dce954a666cba9bdaa238502"
     "28dc3b89ca805b675a19b76bf274341f23824d26c0b86f5393554a7daca1dd09",
     1},
    {&secp256k1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     1,
     "86e3a383c1274b5840d202652a932c643fe6b967a0c3ce4c1d9265f93632d93d"
     "53aa3e0df25934415504afd4a23f3bad4777a70c7c6c757a267f38d37665daff",
     0},
    {&secp256k1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     2,
     "01292e914ff0ae395f0cbe0db1b31cb1e324b6acd5834ab77157aa1eeb832dcb"
     "2dec582e878444370c9db1219e003931aa006b7493ebee413e3e691ec6444bcc",
     1},
    {&secp256k1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     0,
     "b5c108e80ca57e1ccecdba62ff68b9b6a9ad04cf883f51849daeff1334135d65"
     "205f8654ab04ffa3a4943fc57c122ac4889b619d80e5c43cc976704ef2fda6ec",
     1},
    {&secp256k1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     1,
     "cdf531458ed22d283106ee8d3b30fcf3c49e3f56bab8d7c2dc93fd40980eb2a0"
     "5cb51e51c967772ae81630b5471746fd3c2ef8a576a98d974c281fe5e74c2474",
     1},
    {&secp256k1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     2,
     "e3935737ef2a898d65af51e677755cafd614c5e7b60be16ec05cc01914ca8be1"
     "33b47456ed5998050343b1a86171e933904096824a0376bce8141952ddc3c25e",
     0},
    {&secp256k1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     0,
     "11995437ee594990f1a4eb6538acebcc2b14423f16d19610b4944c097a043e62"
     "234b958b3f72834666edf1888aadedd6a10ef73f08da00346c19a479a4594a7b",
     0},
    {&secp256k1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     1,
     "ea875e22438994ab1bf0ae973b0f98a1f5b8c25e6b9463261061c61fa10d7fbd"
     "5d517db62c624c0d2406ab5ce1f16896f3f2b142d60b3ab8b893c87275118bc8",
     1},
    {&secp256k1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     2,
     "79a92cb43e1c2030b9478ef041a7caf55a25567fddecd24519aeaa373a256a28"
     "5a368677251c130d339456567bad71f2d46c322b18e1afb80253caf243a2b1d3",
     1},
    {&secp256k1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     0,
     "0dbcb1c6493ad05a419cfac11ed0183142b41903a9f49de018d3a1d0c91bf972"
     "63617d9ad195ade6e7bf2dc3170c5f8b8ad15aea5cd919124302e951ca6bcf87",
     0},
    {&secp256k1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     1,
     "742770f9824abf2ed522e9996065e0f88bdb0c50bc16dcd8acaed6756014c761"
     "37e9b5a57bde24b93780075dfc656278601cb09318475643955aeaf6d9aa5d88",
     0},
    {&secp256k1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     2,
     "032c5efcf46e53213d5a77c3cac5b6e96085de41da3cb7ea0cdf9a7b4fdb12aa"
     "05d0952ffbd560bf50f981ee346f742758aa2ac896cc955494bc7fc791806274",
     1},
    {&nist256p1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     0,
     "1e81cf283dec9fac4c599c439855944d20db37a896882e4a30c10d4619f8d9af"
     "017f16b8ff29ec5c1d26dd384b13717d3b11c778b5196bd68ec40859d0fe1184",
     1},
    {&nist256p1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     1,
     "b15ea75a13286cd33e658bc4c495402b4d0a9e4d039556f7905f5f21dc30968a"
     "4cb11cf1812c10f385923a3d8ca3b1dcde21be4062e3bf4dbe5d5e2a1bee1eca",
     0},
    {&nist256p1,
     "d1462ed929f5a654e66798c1dcef2bd5f9c5309029d6d13bf85e97ea7a8b2aa6",
     "5429d026716c75a567e1e513e9671a8208ecbc7d4ca4cd142ae378eba2190105",
     2,
     "13c0673a758bc51389bfb5af58d1dc3353e030516c9538984bbb070ff7e1b829"
     "6e28f3d810902d2da648392992d579ab630c07bdbf559335347f64d4ffa0ec2f",
     1},
    {&nist256p1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     0,
     "4579e1897f1be88d429b249e75b75ea70b2047c9c367267db5cf8ab70db99a23"
     "7d43035f9921cbd14df853d1f7176bd1cac8216728e8daccf02bca12367e286f",
     1},
    {&nist256p1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     1,
     "9ae947764132781df322570a2baa52e0461672d3640f093c31a98d23dda21b37"
     "596b71f3c94e63d36f2bbeeb498d3d83ce43860513a9253e848c5aa927cb6253",
     0},
    {&nist256p1,
     "e27deae8d923de942e456f28efa14f0bc32ee08890086de6f628d5d5bcbc47aa",
     "ff17595b9bd986f9281c8d9aa3536bb129e823802dc089dbf87e26394ddae061",
     2,
     "1698910604daa367beb747919344f4cee2ebf48c874297cf1186aa5aa8c3fcd8"
     "21da3e1b5f000a572e14ba0d933de471ea943f4f7501a1d1a9310df7d8faee30",
     0},
    {&nist256p1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     0,
     "aa2dd21464e0e4f3530dba6ee5ad109e57143174d5f424464261fec2b84500e3"
     "28dc8542ece0c0b6406c64a5f3404cba63ded573c68519dc2fd6c8eab4fd5f2b",
     1},
    {&nist256p1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     1,
     "2de9d2a7d85ebb85f502f3e7a24d4b9df916a3af127028c5b02524b10b87ee9e"
     "191b7ca98efde12aed9a18ce239d0c88168e82f1f6bc4a9f3b81ea91e1a46840",
     1},
    {&nist256p1,
     "96ad9e473adfa94163084c69b3e5fd68745d0dc38b75356f3e2ffced911e8fcc",
     "cedaa33d2cff1b7b00a007ee7af4787762c826eebedb4f732c4251c024199698",
     2,
     "026810d09e4316b335fda6d2e551be7fd902c3ec88e9c8a7c3cc6a54a9b7235c"
     "593bfba17539d8a0b37844197cc071720122faed7e8a00c1b47abd480bb37052",
     0},
    {&nist256p1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     0,
     "85a33e9e0aae6dd568e13ee50fcae997178fc5543447958d3fa8d6906f94311b"
     "2b7ace5590c49cb49a271f3ef166442e8db7d321f8961ff2d33d4dc51b4a40df",
     1},
    {&nist256p1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     1,
     "2e44cc4efff17ccb3fdaae4948b35313abfc74601204050e2cf8d3226bc29e4b"
     "0e3fdd974a81c3d534c2d26aaee26bc627fdb044c3faa38d47e6bb4821c1875c",
     0},
    {&nist256p1,
     "cd1ff35f88b977b5622848b09ea0c9829ecf59a16290c4f9498c6d476ce6a37e",
     "9836695b9b76731dabe6bf643fe94a37ef11d42783d610cc760ecacc4dc76661",
     2,
     "a1fc9c7fede31f3b12efadd77d1c1555a5b856c4d22b23451a51f58108490d30"
     "2cc7c8bbecdf3b4bcb7a57cd14272df71260c43b96225d315d9f74a33d9ca53d",
     1},
};
// clang-format on

#define VECTOR_COUNT (sizeof(VECTORS) / sizeof(VECTORS[0]))

static int rejections_left = 0;

static int reject_n_times(uint8_t by, uint8_t sig[64]) {
  (void)by;
  (void)sig;
  return rejections_left-- <= 0;
}

static void from_hex(const char *hex, uint8_t *out, size_t len) {
  for (size_t i = 0; i < len; i++) {
    unsigned int byte = 0;
    sscanf(hex + 2 * i, "%2x", &byte);
    out[i] = (uint8_t)byte;
  }
}

static int check(size_t index, int use_pby, int use_canonical) {
  const nonce_vector *v = &VECTORS[index];
  uint8_t priv_key[32] = {0}, digest[32] = {0};
  uint8_t expected[64] = {0}, sig[64] = {0};
  uint8_t by = 0xff;

  from_hex(v->priv_key, priv_key, sizeof(priv_key));
  from_hex(v->digest, digest, sizeof(digest));
  from_hex(v->sig, expected, sizeof(expected));

  rejections_left = v->attempt;
  int res =
      ecdsa_sign_digest(v->curve, priv_key, digest, sig, use_pby ? &by : NULL,
                        use_canonical ? reject_n_times : NULL);

  if (res == 0 && memcmp(sig, expected, sizeof(sig)) == 0 &&
      (!use_pby || by == v->by)) {
    return 0;
  }
  printf("FAIL vector %u: pby=%d is_canonical=%d attempt=%d\n",
         (unsigned int)index, use_pby, use_canonical, v->attempt);
  return 1;
}

int main(void) {
  int checks = 0, failures = 0;

  for (size_t i = 0; i < VECTOR_COUNT; i++) {
    for (int use_pby = 0; use_pby <= 1; use_pby++) {
      failures += check(i, use_pby, 1);
      checks++;
      if (VECTORS[i].attempt == 0) {
        failures += check(i, use_pby, 0);
        checks++;
      }
    }
  }

  if (failures != 0) {
    printf(
        "%d of %d checks failed: signatures do not use the RFC 6979 nonce. Do "
        "not merge, this can leak private keys.\n",
        failures, checks);
    return 1;
  }
  printf("OK, %d checks passed\n", checks);
  return 0;
}
