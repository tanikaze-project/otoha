// The functions of musl's libm (src/math, git commit 7813e9119eb5fe681b6750b8a033a0490bca0941)
// that precise_math uses, as restrict(cpu, amp) C++.
// musl is licensed under the MIT license:
//
//   Copyright (c) 2005-2020 Rich Felker, et al.
//
//   Permission is hereby granted, free of charge, to any person obtaining a copy of this
//   software and associated documentation files (the "Software"), to deal in the Software
//   without restriction, including without limitation the rights to use, copy, modify, merge,
//   publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons
//   to whom the Software is furnished to do so, subject to the following conditions:
//
//   The above copyright notice and this permission notice shall be included in all copies or
//   substantial portions of the Software.
//
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
//   INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
//   PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
//   FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
//   OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//   DEALINGS IN THE SOFTWARE.
//
// Much of musl's math code is Copyright (C) 1993,2004 Sun Microsystems, (C) 2003-2011 David
// Schultz, (C) 2003-2009 Steven G. Kargl, (C) 2003-2009 Bruce D. Evans, (C) 2008 Stephen L.
// Moshier or (C) 2017-2018 Arm Limited, under the terms kept in the comments of each section
// below.
#pragma once

#include <nanoha_libm_support.h>

// musl's C, kept as written, trips C++ style warnings (shifts of the 64-bit word type next to
// comparisons, designated initializers out of declaration order, doubled parentheses).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Woverloaded-shift-op-parentheses"
#pragma clang diagnostic ignored "-Wparentheses-equality"
#pragma clang diagnostic ignored "-Wreorder-init-list"
#pragma clang diagnostic ignored "-Wshift-op-parentheses"

namespace Concurrency {
namespace details {
namespace __libm {
struct exp_data {
  double invln2N;
  double shift;
  double negln2hiN;
  double negln2loN;
  double poly[4];
  double exp2_shift;
  double exp2_poly[5];
  uint64_t tab[2 * (1 << 7)];
};
struct exp2f_data {
  uint64_t tab[1 << 5];
  double shift_scaled;
  double poly[3];
  double shift;
  double invln2_scaled;
  double poly_scaled[3];
};
struct log_data {
  double ln2hi;
  double ln2lo;
  double poly[6 - 1];
  double poly1[12 - 1];
  struct {
    double invc, logc;
  } tab[1 << 7];
  struct {
    double chi, clo;
  } tab2[1 << 7];
};
struct log2_data {
  double invln2hi;
  double invln2lo;
  double poly[7 - 1];
  double poly1[11 - 1];
  struct {
    double invc, logc;
  } tab[1 << 6];
  struct {
    double chi, clo;
  } tab2[1 << 6];
};
struct logf_data {
  struct {
    double invc, logc;
  } tab[1 << 4];
  double ln2;
  double poly[4 - 1];
};
struct log2f_data {
  struct {
    double invc, logc;
  } tab[1 << 4];
  double poly[4];
};
struct pow_log_data {
  double ln2hi;
  double ln2lo;
  double poly[8 - 1];
  struct {
    double invc, pad, logc, logctail;
  } tab[1 << 7];
};
struct powf_log2_data {
  struct {
    double invc, logc;
  } tab[1 << 4];
  double poly[5];
};

namespace _exp_data {
/*
 * Shared data between exp, exp2 and pow.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr exp_data __exp_data = {
    .invln2N = 0x1.71547652b82fep0 * (1 << 7),
    .negln2hiN = -0x1.62e42fefa0000p-8,
    .negln2loN = -0x1.cf79abc9e3b3ap-47,
    .shift = 0x1.8p52,
    .poly =
        {
               0x1.ffffffffffdbdp-2, 0x1.555555555543cp-3,
               0x1.55555cf172b91p-5, 0x1.1111167a4d017p-7,
               },
    .exp2_shift = 0x1.8p52 / (1 << 7),
    .exp2_poly =
        {
               0x1.62e42fefa39efp-1, 0x1.ebfbdff82c424p-3,
               0x1.c6b08d70cf4b5p-5, 0x1.3b2abd24650ccp-7,
               0x1.5d7e09b4e3a84p-10, },
    .tab =
        {
               0x0, uint64_t(0x3ff0000000000000ULL),
               uint64_t(0x3c9b3b4f1a88bf6eULL),
               uint64_t(0x3feff63da9fb3335ULL),
               uint64_t(0xbc7160139cd8dc5dULL),
               uint64_t(0x3fefec9a3e778061ULL),
               uint64_t(0xbc905e7a108766d1ULL),
               uint64_t(0x3fefe315e86e7f85ULL),
               uint64_t(0x3c8cd2523567f613ULL),
               uint64_t(0x3fefd9b0d3158574ULL),
               uint64_t(0xbc8bce8023f98efaULL),
               uint64_t(0x3fefd06b29ddf6deULL),
               uint64_t(0x3c60f74e61e6c861ULL),
               uint64_t(0x3fefc74518759bc8ULL),
               uint64_t(0x3c90a3e45b33d399ULL),
               uint64_t(0x3fefbe3ecac6f383ULL),
               uint64_t(0x3c979aa65d837b6dULL),
               uint64_t(0x3fefb5586cf9890fULL),
               uint64_t(0x3c8eb51a92fdeffcULL),
               uint64_t(0x3fefac922b7247f7ULL),
               uint64_t(0x3c3ebe3d702f9cd1ULL),
               uint64_t(0x3fefa3ec32d3d1a2ULL),
               uint64_t(0xbc6a033489906e0bULL),
               uint64_t(0x3fef9b66affed31bULL),
               uint64_t(0xbc9556522a2fbd0eULL),
               uint64_t(0x3fef9301d0125b51ULL),
               uint64_t(0xbc5080ef8c4eea55ULL),
               uint64_t(0x3fef8abdc06c31ccULL),
               uint64_t(0xbc91c923b9d5f416ULL),
               uint64_t(0x3fef829aaea92de0ULL),
               uint64_t(0x3c80d3e3e95c55afULL),
               uint64_t(0x3fef7a98c8a58e51ULL),
               uint64_t(0xbc801b15eaa59348ULL),
               uint64_t(0x3fef72b83c7d517bULL),
               uint64_t(0xbc8f1ff055de323dULL),
               uint64_t(0x3fef6af9388c8deaULL),
               uint64_t(0x3c8b898c3f1353bfULL),
               uint64_t(0x3fef635beb6fcb75ULL),
               uint64_t(0xbc96d99c7611eb26ULL),
               uint64_t(0x3fef5be084045cd4ULL),
               uint64_t(0x3c9aecf73e3a2f60ULL),
               uint64_t(0x3fef54873168b9aaULL),
               uint64_t(0xbc8fe782cb86389dULL),
               uint64_t(0x3fef4d5022fcd91dULL),
               uint64_t(0x3c8a6f4144a6c38dULL),
               uint64_t(0x3fef463b88628cd6ULL),
               uint64_t(0x3c807a05b0e4047dULL),
               uint64_t(0x3fef3f49917ddc96ULL),
               uint64_t(0x3c968efde3a8a894ULL),
               uint64_t(0x3fef387a6e756238ULL),
               uint64_t(0x3c875e18f274487dULL),
               uint64_t(0x3fef31ce4fb2a63fULL),
               uint64_t(0x3c80472b981fe7f2ULL),
               uint64_t(0x3fef2b4565e27cddULL),
               uint64_t(0xbc96b87b3f71085eULL),
               uint64_t(0x3fef24dfe1f56381ULL),
               uint64_t(0x3c82f7e16d09ab31ULL),
               uint64_t(0x3fef1e9df51fdee1ULL),
               uint64_t(0xbc3d219b1a6fbffaULL),
               uint64_t(0x3fef187fd0dad990ULL),
               uint64_t(0x3c8b3782720c0ab4ULL),
               uint64_t(0x3fef1285a6e4030bULL),
               uint64_t(0x3c6e149289cecb8fULL),
               uint64_t(0x3fef0cafa93e2f56ULL),
               uint64_t(0x3c834d754db0abb6ULL),
               uint64_t(0x3fef06fe0a31b715ULL),
               uint64_t(0x3c864201e2ac744cULL),
               uint64_t(0x3fef0170fc4cd831ULL),
               uint64_t(0x3c8fdd395dd3f84aULL),
               uint64_t(0x3feefc08b26416ffULL),
               uint64_t(0xbc86a3803b8e5b04ULL),
               uint64_t(0x3feef6c55f929ff1ULL),
               uint64_t(0xbc924aedcc4b5068ULL),
               uint64_t(0x3feef1a7373aa9cbULL),
               uint64_t(0xbc9907f81b512d8eULL),
               uint64_t(0x3feeecae6d05d866ULL),
               uint64_t(0xbc71d1e83e9436d2ULL),
               uint64_t(0x3feee7db34e59ff7ULL),
               uint64_t(0xbc991919b3ce1b15ULL),
               uint64_t(0x3feee32dc313a8e5ULL),
               uint64_t(0x3c859f48a72a4c6dULL),
               uint64_t(0x3feedea64c123422ULL),
               uint64_t(0xbc9312607a28698aULL),
               uint64_t(0x3feeda4504ac801cULL),
               uint64_t(0xbc58a78f4817895bULL),
               uint64_t(0x3feed60a21f72e2aULL),
               uint64_t(0xbc7c2c9b67499a1bULL),
               uint64_t(0x3feed1f5d950a897ULL),
               uint64_t(0x3c4363ed60c2ac11ULL),
               uint64_t(0x3feece086061892dULL),
               uint64_t(0x3c9666093b0664efULL),
               uint64_t(0x3feeca41ed1d0057ULL),
               uint64_t(0x3c6ecce1daa10379ULL),
               uint64_t(0x3feec6a2b5c13cd0ULL),
               uint64_t(0x3c93ff8e3f0f1230ULL),
               uint64_t(0x3feec32af0d7d3deULL),
               uint64_t(0x3c7690cebb7aafb0ULL),
               uint64_t(0x3feebfdad5362a27ULL),
               uint64_t(0x3c931dbdeb54e077ULL),
               uint64_t(0x3feebcb299fddd0dULL),
               uint64_t(0xbc8f94340071a38eULL),
               uint64_t(0x3feeb9b2769d2ca7ULL),
               uint64_t(0xbc87deccdc93a349ULL),
               uint64_t(0x3feeb6daa2cf6642ULL),
               uint64_t(0xbc78dec6bd0f385fULL),
               uint64_t(0x3feeb42b569d4f82ULL),
               uint64_t(0xbc861246ec7b5cf6ULL),
               uint64_t(0x3feeb1a4ca5d920fULL),
               uint64_t(0x3c93350518fdd78eULL),
               uint64_t(0x3feeaf4736b527daULL),
               uint64_t(0x3c7b98b72f8a9b05ULL),
               uint64_t(0x3feead12d497c7fdULL),
               uint64_t(0x3c9063e1e21c5409ULL),
               uint64_t(0x3feeab07dd485429ULL),
               uint64_t(0x3c34c7855019c6eaULL),
               uint64_t(0x3feea9268a5946b7ULL),
               uint64_t(0x3c9432e62b64c035ULL),
               uint64_t(0x3feea76f15ad2148ULL),
               uint64_t(0xbc8ce44a6199769fULL),
               uint64_t(0x3feea5e1b976dc09ULL),
               uint64_t(0xbc8c33c53bef4da8ULL),
               uint64_t(0x3feea47eb03a5585ULL),
               uint64_t(0xbc845378892be9aeULL),
               uint64_t(0x3feea34634ccc320ULL),
               uint64_t(0xbc93cedd78565858ULL),
               uint64_t(0x3feea23882552225ULL),
               uint64_t(0x3c5710aa807e1964ULL),
               uint64_t(0x3feea155d44ca973ULL),
               uint64_t(0xbc93b3efbf5e2228ULL),
               uint64_t(0x3feea09e667f3bcdULL),
               uint64_t(0xbc6a12ad8734b982ULL),
               uint64_t(0x3feea012750bdabfULL),
               uint64_t(0xbc6367efb86da9eeULL),
               uint64_t(0x3fee9fb23c651a2fULL),
               uint64_t(0xbc80dc3d54e08851ULL),
               uint64_t(0x3fee9f7df9519484ULL),
               uint64_t(0xbc781f647e5a3ecfULL),
               uint64_t(0x3fee9f75e8ec5f74ULL),
               uint64_t(0xbc86ee4ac08b7db0ULL),
               uint64_t(0x3fee9f9a48a58174ULL),
               uint64_t(0xbc8619321e55e68aULL),
               uint64_t(0x3fee9feb564267c9ULL),
               uint64_t(0x3c909ccb5e09d4d3ULL),
               uint64_t(0x3feea0694fde5d3fULL),
               uint64_t(0xbc7b32dcb94da51dULL),
               uint64_t(0x3feea11473eb0187ULL),
               uint64_t(0x3c94ecfd5467c06bULL),
               uint64_t(0x3feea1ed0130c132ULL),
               uint64_t(0x3c65ebe1abd66c55ULL),
               uint64_t(0x3feea2f336cf4e62ULL),
               uint64_t(0xbc88a1c52fb3cf42ULL),
               uint64_t(0x3feea427543e1a12ULL),
               uint64_t(0xbc9369b6f13b3734ULL),
               uint64_t(0x3feea589994cce13ULL),
               uint64_t(0xbc805e843a19ff1eULL),
               uint64_t(0x3feea71a4623c7adULL),
               uint64_t(0xbc94d450d872576eULL),
               uint64_t(0x3feea8d99b4492edULL),
               uint64_t(0x3c90ad675b0e8a00ULL),
               uint64_t(0x3feeaac7d98a6699ULL),
               uint64_t(0x3c8db72fc1f0eab4ULL),
               uint64_t(0x3feeace5422aa0dbULL),
               uint64_t(0xbc65b6609cc5e7ffULL),
               uint64_t(0x3feeaf3216b5448cULL),
               uint64_t(0x3c7bf68359f35f44ULL),
               uint64_t(0x3feeb1ae99157736ULL),
               uint64_t(0xbc93091fa71e3d83ULL),
               uint64_t(0x3feeb45b0b91ffc6ULL),
               uint64_t(0xbc5da9b88b6c1e29ULL),
               uint64_t(0x3feeb737b0cdc5e5ULL),
               uint64_t(0xbc6c23f97c90b959ULL),
               uint64_t(0x3feeba44cbc8520fULL),
               uint64_t(0xbc92434322f4f9aaULL),
               uint64_t(0x3feebd829fde4e50ULL),
               uint64_t(0xbc85ca6cd7668e4bULL),
               uint64_t(0x3feec0f170ca07baULL),
               uint64_t(0x3c71affc2b91ce27ULL),
               uint64_t(0x3feec49182a3f090ULL),
               uint64_t(0x3c6dd235e10a73bbULL),
               uint64_t(0x3feec86319e32323ULL),
               uint64_t(0xbc87c50422622263ULL),
               uint64_t(0x3feecc667b5de565ULL),
               uint64_t(0x3c8b1c86e3e231d5ULL),
               uint64_t(0x3feed09bec4a2d33ULL),
               uint64_t(0xbc91bbd1d3bcbb15ULL),
               uint64_t(0x3feed503b23e255dULL),
               uint64_t(0x3c90cc319cee31d2ULL),
               uint64_t(0x3feed99e1330b358ULL),
               uint64_t(0x3c8469846e735ab3ULL),
               uint64_t(0x3feede6b5579fdbfULL),
               uint64_t(0xbc82dfcd978e9db4ULL),
               uint64_t(0x3feee36bbfd3f37aULL),
               uint64_t(0x3c8c1a7792cb3387ULL),
               uint64_t(0x3feee89f995ad3adULL),
               uint64_t(0xbc907b8f4ad1d9faULL),
               uint64_t(0x3feeee07298db666ULL),
               uint64_t(0xbc55c3d956dcaebaULL),
               uint64_t(0x3feef3a2b84f15fbULL),
               uint64_t(0xbc90a40e3da6f640ULL),
               uint64_t(0x3feef9728de5593aULL),
               uint64_t(0xbc68d6f438ad9334ULL),
               uint64_t(0x3feeff76f2fb5e47ULL),
               uint64_t(0xbc91eee26b588a35ULL),
               uint64_t(0x3fef05b030a1064aULL),
               uint64_t(0x3c74ffd70a5fddcdULL),
               uint64_t(0x3fef0c1e904bc1d2ULL),
               uint64_t(0xbc91bdfbfa9298acULL),
               uint64_t(0x3fef12c25bd71e09ULL),
               uint64_t(0x3c736eae30af0cb3ULL),
               uint64_t(0x3fef199bdd85529cULL),
               uint64_t(0x3c8ee3325c9ffd94ULL),
               uint64_t(0x3fef20ab5fffd07aULL),
               uint64_t(0x3c84e08fd10959acULL),
               uint64_t(0x3fef27f12e57d14bULL),
               uint64_t(0x3c63cdaf384e1a67ULL),
               uint64_t(0x3fef2f6d9406e7b5ULL),
               uint64_t(0x3c676b2c6c921968ULL),
               uint64_t(0x3fef3720dcef9069ULL),
               uint64_t(0xbc808a1883ccb5d2ULL),
               uint64_t(0x3fef3f0b555dc3faULL),
               uint64_t(0xbc8fad5d3ffffa6fULL),
               uint64_t(0x3fef472d4a07897cULL),
               uint64_t(0xbc900dae3875a949ULL),
               uint64_t(0x3fef4f87080d89f2ULL),
               uint64_t(0x3c74a385a63d07a7ULL),
               uint64_t(0x3fef5818dcfba487ULL),
               uint64_t(0xbc82919e2040220fULL),
               uint64_t(0x3fef60e316c98398ULL),
               uint64_t(0x3c8e5a50d5c192acULL),
               uint64_t(0x3fef69e603db3285ULL),
               uint64_t(0x3c843a59ac016b4bULL),
               uint64_t(0x3fef7321f301b460ULL),
               uint64_t(0xbc82d52107b43e1fULL),
               uint64_t(0x3fef7c97337b9b5fULL),
               uint64_t(0xbc892ab93b470dc9ULL),
               uint64_t(0x3fef864614f5a129ULL),
               uint64_t(0x3c74b604603a88d3ULL),
               uint64_t(0x3fef902ee78b3ff6ULL),
               uint64_t(0x3c83c5ec519d7271ULL),
               uint64_t(0x3fef9a51fbc74c83ULL),
               uint64_t(0xbc8ff7128fd391f0ULL),
               uint64_t(0x3fefa4afa2a490daULL),
               uint64_t(0xbc8dae98e223747dULL),
               uint64_t(0x3fefaf482d8e67f1ULL),
               uint64_t(0x3c8ec3bc41aa2008ULL),
               uint64_t(0x3fefba1bee615a27ULL),
               uint64_t(0x3c842b94c3a9eb32ULL),
               uint64_t(0x3fefc52b376bba97ULL),
               uint64_t(0x3c8a64a931d185eeULL),
               uint64_t(0x3fefd0765b6e4540ULL),
               uint64_t(0xbc8e37bae43be3edULL),
               uint64_t(0x3fefdbfdad9cbe14ULL),
               uint64_t(0x3c77893b4d91cd9dULL),
               uint64_t(0x3fefe7c1819e90d8ULL),
               uint64_t(0x3c5305c14160cc89ULL),
               uint64_t(0x3feff3c22b8f71f1ULL),
               },
};
}  // namespace _exp_data
using _exp_data::__exp_data;

namespace _exp2f_data {
/*
 * Shared data between expf, exp2f and powf.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr exp2f_data __exp2f_data = {
    .tab =
        {
              uint64_t(0x3ff0000000000000ULL), uint64_t(0x3fefd9b0d3158574ULL), uint64_t(0x3fefb5586cf9890fULL), uint64_t(0x3fef9301d0125b51ULL),
              uint64_t(0x3fef72b83c7d517bULL), uint64_t(0x3fef54873168b9aaULL), uint64_t(0x3fef387a6e756238ULL), uint64_t(0x3fef1e9df51fdee1ULL),
              uint64_t(0x3fef06fe0a31b715ULL), uint64_t(0x3feef1a7373aa9cbULL), uint64_t(0x3feedea64c123422ULL), uint64_t(0x3feece086061892dULL),
              uint64_t(0x3feebfdad5362a27ULL), uint64_t(0x3feeb42b569d4f82ULL), uint64_t(0x3feeab07dd485429ULL), uint64_t(0x3feea47eb03a5585ULL),
              uint64_t(0x3feea09e667f3bcdULL), uint64_t(0x3fee9f75e8ec5f74ULL), uint64_t(0x3feea11473eb0187ULL), uint64_t(0x3feea589994cce13ULL),
              uint64_t(0x3feeace5422aa0dbULL), uint64_t(0x3feeb737b0cdc5e5ULL), uint64_t(0x3feec49182a3f090ULL), uint64_t(0x3feed503b23e255dULL),
              uint64_t(0x3feee89f995ad3adULL), uint64_t(0x3feeff76f2fb5e47ULL), uint64_t(0x3fef199bdd85529cULL), uint64_t(0x3fef3720dcef9069ULL),
              uint64_t(0x3fef5818dcfba487ULL), uint64_t(0x3fef7c97337b9b5fULL), uint64_t(0x3fefa4afa2a490daULL), uint64_t(0x3fefd0765b6e4540ULL),
              },
    .shift_scaled = 0x1.8p+52 / (1 << 5),
    .poly =
        {
              0x1.c6af84b912394p-5, 0x1.ebfce50fac4f3p-3,
              0x1.62e42ff0c52d6p-1, },
    .shift = 0x1.8p+52,
    .invln2_scaled = 0x1.71547652b82fep+0 * (1 << 5),
    .poly_scaled =
        {
              0x1.c6af84b912394p-5 / (1 << 5) / (1 << 5) / (1 << 5),
              0x1.ebfce50fac4f3p-3 / (1 << 5) / (1 << 5),
              0x1.62e42ff0c52d6p-1 / (1 << 5),
              },
};
}  // namespace _exp2f_data
using _exp2f_data::__exp2f_data;

namespace _log_data {
/*
 * Data for log.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr log_data __log_data = {
    .ln2hi = 0x1.62e42fefa3800p-1,
    .ln2lo = 0x1.ef35793c76730p-45,
    .poly1 =
        {
                -0x1p-1,
                0x1.5555555555577p-2, -0x1.ffffffffffdcbp-3,
                0x1.999999995dd0cp-3, -0x1.55555556745a7p-3,
                0x1.24924a344de3p-3, -0x1.fffffa4423d65p-4,
                0x1.c7184282ad6cap-4, -0x1.999eb43b068ffp-4,
                0x1.78182f7afd085p-4, -0x1.5521375d145cdp-4,
                },
    .poly =
        {
                -0x1.0000000000001p-1,
                0x1.555555551305bp-2, -0x1.fffffffeb459p-3,
                0x1.999b324f10111p-3, -0x1.55575e506c89fp-3,
                },
    .tab =
        {
                {0x1.734f0c3e0de9fp+0, -0x1.7cc7f79e69000p-2}, {0x1.713786a2ce91fp+0, -0x1.76feec20d0000p-2}, {0x1.6f26008fab5a0p+0, -0x1.713e31351e000p-2},
                {0x1.6d1a61f138c7dp+0, -0x1.6b85b38287800p-2}, {0x1.6b1490bc5b4d1p+0, -0x1.65d5590807800p-2}, {0x1.69147332f0cbap+0, -0x1.602d076180000p-2},
                {0x1.6719f18224223p+0, -0x1.5a8ca86909000p-2}, {0x1.6524f99a51ed9p+0, -0x1.54f4356035000p-2}, {0x1.63356aa8f24c4p+0, -0x1.4f637c36b4000p-2},
                {0x1.614b36b9ddc14p+0, -0x1.49da7fda85000p-2}, {0x1.5f66452c65c4cp+0, -0x1.445923989a800p-2}, {0x1.5d867b5912c4fp+0, -0x1.3edf439b0b800p-2},
                {0x1.5babccb5b90dep+0, -0x1.396ce448f7000p-2}, {0x1.59d61f2d91a78p+0, -0x1.3401e17bda000p-2}, {0x1.5805612465687p+0, -0x1.2e9e2ef468000p-2},
                {0x1.56397cee76bd3p+0, -0x1.2941b3830e000p-2}, {0x1.54725e2a77f93p+0, -0x1.23ec58cda8800p-2}, {0x1.52aff42064583p+0, -0x1.1e9e129279000p-2},
                {0x1.50f22dbb2bddfp+0, -0x1.1956d2b48f800p-2}, {0x1.4f38f4734ded7p+0, -0x1.141679ab9f800p-2}, {0x1.4d843cfde2840p+0, -0x1.0edd094ef9800p-2},
                {0x1.4bd3ec078a3c8p+0, -0x1.09aa518db1000p-2}, {0x1.4a27fc3e0258ap+0, -0x1.047e65263b800p-2}, {0x1.4880524d48434p+0, -0x1.feb224586f000p-3},
                {0x1.46dce1b192d0bp+0, -0x1.f474a7517b000p-3}, {0x1.453d9d3391854p+0, -0x1.ea4443d103000p-3}, {0x1.43a2744b4845ap+0, -0x1.e020d44e9b000p-3},
                {0x1.420b54115f8fbp+0, -0x1.d60a22977f000p-3}, {0x1.40782da3ef4b1p+0, -0x1.cc00104959000p-3}, {0x1.3ee8f5d57fe8fp+0, -0x1.c202956891000p-3},
                {0x1.3d5d9a00b4ce9p+0, -0x1.b81178d811000p-3}, {0x1.3bd60c010c12bp+0, -0x1.ae2c9ccd3d000p-3}, {0x1.3a5242b75dab8p+0, -0x1.a45402e129000p-3},
                {0x1.38d22cd9fd002p+0, -0x1.9a877681df000p-3}, {0x1.3755bc5847a1cp+0, -0x1.90c6d69483000p-3}, {0x1.35dce49ad36e2p+0, -0x1.87120a645c000p-3},
                {0x1.34679984dd440p+0, -0x1.7d68fb4143000p-3}, {0x1.32f5cceffcb24p+0, -0x1.73cb83c627000p-3}, {0x1.3187775a10d49p+0, -0x1.6a39a9b376000p-3},
                {0x1.301c8373e3990p+0, -0x1.60b3154b7a000p-3}, {0x1.2eb4ebb95f841p+0, -0x1.5737d76243000p-3}, {0x1.2d50a0219a9d1p+0, -0x1.4dc7b8fc23000p-3},
                {0x1.2bef9a8b7fd2ap+0, -0x1.4462c51d20000p-3}, {0x1.2a91c7a0c1babp+0, -0x1.3b08abc830000p-3}, {0x1.293726014b530p+0, -0x1.31b996b490000p-3},
                {0x1.27dfa5757a1f5p+0, -0x1.2875490a44000p-3}, {0x1.268b39b1d3bbfp+0, -0x1.1f3b9f879a000p-3}, {0x1.2539d838ff5bdp+0, -0x1.160c8252ca000p-3},
                {0x1.23eb7aac9083bp+0, -0x1.0ce7f57f72000p-3}, {0x1.22a012ba940b6p+0, -0x1.03cdc49fea000p-3}, {0x1.2157996cc4132p+0, -0x1.f57bdbc4b8000p-4},
                {0x1.201201dd2fc9bp+0, -0x1.e370896404000p-4}, {0x1.1ecf4494d480bp+0, -0x1.d17983ef94000p-4}, {0x1.1d8f5528f6569p+0, -0x1.bf9674ed8a000p-4},
                {0x1.1c52311577e7cp+0, -0x1.adc79202f6000p-4}, {0x1.1b17c74cb26e9p+0, -0x1.9c0c3e7288000p-4}, {0x1.19e010c2c1ab6p+0, -0x1.8a646b372c000p-4},
                {0x1.18ab07bb670bdp+0, -0x1.78d01b3ac0000p-4}, {0x1.1778a25efbcb6p+0, -0x1.674f145380000p-4}, {0x1.1648d354c31dap+0, -0x1.55e0e6d878000p-4},
                {0x1.151b990275fddp+0, -0x1.4485cdea1e000p-4}, {0x1.13f0ea432d24cp+0, -0x1.333d94d6aa000p-4}, {0x1.12c8b7210f9dap+0, -0x1.22079f8c56000p-4},
                {0x1.11a3028ecb531p+0, -0x1.10e4698622000p-4}, {0x1.107fbda8434afp+0, -0x1.ffa6c6ad20000p-5}, {0x1.0f5ee0f4e6bb3p+0, -0x1.dda8d4a774000p-5},
                {0x1.0e4065d2a9fcep+0, -0x1.bbcece4850000p-5}, {0x1.0d244632ca521p+0, -0x1.9a1894012c000p-5}, {0x1.0c0a77ce2981ap+0, -0x1.788583302c000p-5},
                {0x1.0af2f83c636d1p+0, -0x1.5715e67d68000p-5}, {0x1.09ddb98a01339p+0, -0x1.35c8a49658000p-5}, {0x1.08cabaf52e7dfp+0, -0x1.149e364154000p-5},
                {0x1.07b9f2f4e28fbp+0, -0x1.e72c082eb8000p-6}, {0x1.06ab58c358f19p+0, -0x1.a55f152528000p-6}, {0x1.059eea5ecf92cp+0, -0x1.63d62cf818000p-6},
                {0x1.04949cdd12c90p+0, -0x1.228fb8caa0000p-6}, {0x1.038c6c6f0ada9p+0, -0x1.c317b20f90000p-7}, {0x1.02865137932a9p+0, -0x1.419355daa0000p-7},
                {0x1.0182427ea7348p+0, -0x1.81203c2ec0000p-8}, {0x1.008040614b195p+0, -0x1.0040979240000p-9}, {0x1.fe01ff726fa1ap-1, 0x1.feff384900000p-9},
                {0x1.fa11cc261ea74p-1, 0x1.7dc41353d0000p-7},  {0x1.f6310b081992ep-1, 0x1.3cea3c4c28000p-6},  {0x1.f25f63ceeadcdp-1, 0x1.b9fc114890000p-6},
                {0x1.ee9c8039113e7p-1, 0x1.1b0d8ce110000p-5},  {0x1.eae8078cbb1abp-1, 0x1.58a5bd001c000p-5},  {0x1.e741aa29d0c9bp-1, 0x1.95c8340d88000p-5},
                {0x1.e3a91830a99b5p-1, 0x1.d276aef578000p-5},  {0x1.e01e009609a56p-1, 0x1.07598e598c000p-4},  {0x1.dca01e577bb98p-1, 0x1.253f5e30d2000p-4},
                {0x1.d92f20b7c9103p-1, 0x1.42edd8b380000p-4},  {0x1.d5cac66fb5ccep-1, 0x1.606598757c000p-4},  {0x1.d272caa5ede9dp-1, 0x1.7da76356a0000p-4},
                {0x1.cf26e3e6b2ccdp-1, 0x1.9ab434e1c6000p-4},  {0x1.cbe6da2a77902p-1, 0x1.b78c7bb0d6000p-4},  {0x1.c8b266d37086dp-1, 0x1.d431332e72000p-4},
                {0x1.c5894bd5d5804p-1, 0x1.f0a3171de6000p-4},  {0x1.c26b533bb9f8cp-1, 0x1.067152b914000p-3},  {0x1.bf583eeece73fp-1, 0x1.147858292b000p-3},
                {0x1.bc4fd75db96c1p-1, 0x1.2266ecdca3000p-3},  {0x1.b951e0c864a28p-1, 0x1.303d7a6c55000p-3},  {0x1.b65e2c5ef3e2cp-1, 0x1.3dfc33c331000p-3},
                {0x1.b374867c9888bp-1, 0x1.4ba366b7a8000p-3},  {0x1.b094b211d304ap-1, 0x1.5933928d1f000p-3},  {0x1.adbe885f2ef7ep-1, 0x1.66acd2418f000p-3},
                {0x1.aaf1d31603da2p-1, 0x1.740f8ec669000p-3},  {0x1.a82e63fd358a7p-1, 0x1.815c0f51af000p-3},  {0x1.a5740ef09738bp-1, 0x1.8e92954f68000p-3},
                {0x1.a2c2a90ab4b27p-1, 0x1.9bb3602f84000p-3},  {0x1.a01a01393f2d1p-1, 0x1.a8bed1c2c0000p-3},  {0x1.9d79f24db3c1bp-1, 0x1.b5b515c01d000p-3},
                {0x1.9ae2505c7b190p-1, 0x1.c2967ccbcc000p-3},  {0x1.9852ef297ce2fp-1, 0x1.cf635d5486000p-3},  {0x1.95cbaeea44b75p-1, 0x1.dc1bd3446c000p-3},
                {0x1.934c69de74838p-1, 0x1.e8c01b8cfe000p-3},  {0x1.90d4f2f6752e6p-1, 0x1.f5509c0179000p-3},  {0x1.8e6528effd79dp-1, 0x1.00e6c121fb800p-2},
                {0x1.8bfce9fcc007cp-1, 0x1.071b80e93d000p-2},  {0x1.899c0dabec30ep-1, 0x1.0d46b9e867000p-2},  {0x1.87427aa2317fbp-1, 0x1.13687334bd000p-2},
                {0x1.84f00acb39a08p-1, 0x1.1980d67234800p-2},  {0x1.82a49e8653e55p-1, 0x1.1f8ffe0cc8000p-2},  {0x1.8060195f40260p-1, 0x1.2595fd7636800p-2},
                {0x1.7e22563e0a329p-1, 0x1.2b9300914a800p-2},  {0x1.7beb377dcb5adp-1, 0x1.3187210436000p-2},  {0x1.79baa679725c2p-1, 0x1.377266dec1800p-2},
                {0x1.77907f2170657p-1, 0x1.3d54ffbaf3000p-2},  {0x1.756cadbd6130cp-1, 0x1.432eee32fe000p-2},
                },
    .tab2 =
        {
                {0x1.61000014fb66bp-1, 0x1.e026c91425b3cp-56},  {0x1.63000034db495p-1, 0x1.dbfea48005d41p-55},  {0x1.650000d94d478p-1, 0x1.e7fa786d6a5b7p-55},
                {0x1.67000074e6fadp-1, 0x1.1fcea6b54254cp-57},  {0x1.68ffffedf0faep-1, -0x1.c7e274c590efdp-56}, {0x1.6b0000763c5bcp-1, -0x1.ac16848dcda01p-55},
                {0x1.6d0001e5cc1f6p-1, 0x1.33f1c9d499311p-55},  {0x1.6efffeb05f63ep-1, -0x1.e80041ae22d53p-56}, {0x1.710000e86978p-1, 0x1.bff6671097952p-56},
                {0x1.72ffffc67e912p-1, 0x1.c00e226bd8724p-55},  {0x1.74fffdf81116ap-1, -0x1.e02916ef101d2p-57}, {0x1.770000f679c9p-1, -0x1.7fc71cd549c74p-57},
                {0x1.78ffffa7ec835p-1, 0x1.1bec19ef50483p-55},  {0x1.7affffe20c2e6p-1, -0x1.07e1729cc6465p-56}, {0x1.7cfffed3fc9p-1, -0x1.08072087b8b1cp-55},
                {0x1.7efffe9261a76p-1, 0x1.dc0286d9df9aep-55},  {0x1.81000049ca3e8p-1, 0x1.97fd251e54c33p-55},  {0x1.8300017932c8fp-1, -0x1.afee9b630f381p-55},
                {0x1.850000633739cp-1, 0x1.9bfbf6b6535bcp-55},  {0x1.87000204289c6p-1, -0x1.bbf65f3117b75p-55}, {0x1.88fffebf57904p-1, -0x1.9006ea23dcb57p-55},
                {0x1.8b00022bc04dfp-1, -0x1.d00df38e04b0ap-56}, {0x1.8cfffe50c1b8ap-1, -0x1.8007146ff9f05p-55}, {0x1.8effffc918e43p-1, 0x1.3817bd07a7038p-55},
                {0x1.910001efa5fc7p-1, 0x1.93e9176dfb403p-55},  {0x1.9300013467bb9p-1, 0x1.f804e4b980276p-56},  {0x1.94fffe6ee076fp-1, -0x1.f7ef0d9ff622ep-55},
                {0x1.96fffde3c12d1p-1, -0x1.082aa962638bap-56}, {0x1.98ffff4458a0dp-1, -0x1.7801b9164a8efp-55}, {0x1.9afffdd982e3ep-1, -0x1.740e08a5a9337p-55},
                {0x1.9cfffed49fb66p-1, 0x1.fce08c19bep-60},     {0x1.9f00020f19c51p-1, -0x1.a3faa27885b0ap-55}, {0x1.a10001145b006p-1, 0x1.4ff489958da56p-56},
                {0x1.a300007bbf6fap-1, 0x1.cbeab8a2b6d18p-55},  {0x1.a500010971d79p-1, 0x1.8fecadd78793p-55},   {0x1.a70001df52e48p-1, -0x1.f41763dd8abdbp-55},
                {0x1.a90001c593352p-1, -0x1.ebf0284c27612p-55}, {0x1.ab0002a4f3e4bp-1, -0x1.9fd043cff3f5fp-57}, {0x1.acfffd7ae1ed1p-1, -0x1.23ee7129070b4p-55},
                {0x1.aefffee510478p-1, 0x1.a063ee00edea3p-57},  {0x1.b0fffdb650d5bp-1, 0x1.a06c8381f0ab9p-58},  {0x1.b2ffffeaaca57p-1, -0x1.9011e74233c1dp-56},
                {0x1.b4fffd995badcp-1, -0x1.9ff1068862a9fp-56}, {0x1.b7000249e659cp-1, 0x1.aff45d0864f3ep-55},  {0x1.b8ffff987164p-1, 0x1.cfe7796c2c3f9p-56},
                {0x1.bafffd204cb4fp-1, -0x1.3ff27eef22bc4p-57}, {0x1.bcfffd2415c45p-1, -0x1.cffb7ee3bea21p-57}, {0x1.beffff86309dfp-1, -0x1.14103972e0b5cp-55},
                {0x1.c0fffe1b57653p-1, 0x1.bc16494b76a19p-55},  {0x1.c2ffff1fa57e3p-1, -0x1.4feef8d30c6edp-57}, {0x1.c4fffdcbfe424p-1, -0x1.43f68bcec4775p-55},
                {0x1.c6fffed54b9f7p-1, 0x1.47ea3f053e0ecp-55},  {0x1.c8fffeb998fd5p-1, 0x1.383068df992f1p-56},  {0x1.cb0002125219ap-1, -0x1.8fd8e64180e04p-57},
                {0x1.ccfffdd94469cp-1, 0x1.e7ebe1cc7ea72p-55},  {0x1.cefffeafdc476p-1, 0x1.ebe39ad9f88fep-55},  {0x1.d1000169af82bp-1, 0x1.57d91a8b95a71p-56},
                {0x1.d30000d0ff71dp-1, 0x1.9c1906970c7dap-55},  {0x1.d4fffea790fc4p-1, -0x1.80e37c558fe0cp-58}, {0x1.d70002edc87e5p-1, -0x1.f80d64dc10f44p-56},
                {0x1.d900021dc82aap-1, -0x1.47c8f94fd5c5cp-56}, {0x1.dafffd86b0283p-1, 0x1.c7f1dc521617ep-55},  {0x1.dd000296c4739p-1, 0x1.8019eb2ffb153p-55},
                {0x1.defffe54490f5p-1, 0x1.e00d2c652cc89p-57},  {0x1.e0fffcdabf694p-1, -0x1.f8340202d69d2p-56}, {0x1.e2fffdb52c8ddp-1, 0x1.b00c1ca1b0864p-56},
                {0x1.e4ffff24216efp-1, 0x1.2ffa8b094ab51p-56},  {0x1.e6fffe88a5e11p-1, -0x1.7f673b1efbe59p-58}, {0x1.e9000119eff0dp-1, -0x1.4808d5e0bc801p-55},
                {0x1.eafffdfa51744p-1, 0x1.80006d54320b5p-56},  {0x1.ed0001a127fa1p-1, -0x1.002f860565c92p-58}, {0x1.ef00007babcc4p-1, -0x1.540445d35e611p-55},
                {0x1.f0ffff57a8d02p-1, -0x1.ffb3139ef9105p-59}, {0x1.f30001ee58ac7p-1, 0x1.a81acf2731155p-55},  {0x1.f4ffff5823494p-1, 0x1.a3f41d4d7c743p-55},
                {0x1.f6ffffca94c6bp-1, -0x1.202f41c987875p-57}, {0x1.f8fffe1f9c441p-1, 0x1.77dd1f477e74bp-56},  {0x1.fafffd2e0e37ep-1, -0x1.f01199a7ca331p-57},
                {0x1.fd0001c77e49ep-1, 0x1.181ee4bceacb1p-56},  {0x1.feffff7e0c331p-1, -0x1.e05370170875ap-57}, {0x1.00ffff465606ep+0, -0x1.a7ead491c0adap-55},
                {0x1.02ffff3867a58p+0, -0x1.77f69c3fcb2ep-54},  {0x1.04ffffdfc0d17p+0, 0x1.7bffe34cb945bp-54},  {0x1.0700003cd4d82p+0, 0x1.20083c0e456cbp-55},
                {0x1.08ffff9f2cbe8p+0, -0x1.dffdfbe37751ap-57}, {0x1.0b000010cda65p+0, -0x1.13f7faee626ebp-54}, {0x1.0d00001a4d338p+0, 0x1.07dfa79489ff7p-55},
                {0x1.0effffadafdfdp+0, -0x1.7040570d66bcp-56},  {0x1.110000bbafd96p+0, 0x1.e80d4846d0b62p-55},  {0x1.12ffffae5f45dp+0, 0x1.dbffa64fd36efp-54},
                {0x1.150000dd59ad9p+0, 0x1.a0077701250aep-54},  {0x1.170000f21559ap+0, 0x1.dfdf9e2e3deeep-55},  {0x1.18ffffc275426p+0, 0x1.10030dc3b7273p-54},
                {0x1.1b000123d3c59p+0, 0x1.97f7980030188p-54},  {0x1.1cffff8299eb7p+0, -0x1.5f932ab9f8c67p-57}, {0x1.1effff48ad4p+0, 0x1.37fbf9da75bebp-54},
                {0x1.210000c8b86a4p+0, 0x1.f806b91fd5b22p-54},  {0x1.2300003854303p+0, 0x1.3ffc2eb9fbf33p-54},  {0x1.24fffffbcf684p+0, 0x1.601e77e2e2e72p-56},
                {0x1.26ffff52921d9p+0, 0x1.ffcbb767f0c61p-56},  {0x1.2900014933a3cp+0, -0x1.202ca3c02412bp-56}, {0x1.2b00014556313p+0, -0x1.2808233f21f02p-54},
                {0x1.2cfffebfe523bp+0, -0x1.8ff7e384fdcf2p-55}, {0x1.2f0000bb8ad96p+0, -0x1.5ff51503041c5p-55}, {0x1.30ffffb7ae2afp+0, -0x1.10071885e289dp-55},
                {0x1.32ffffeac5f7fp+0, -0x1.1ff5d3fb7b715p-54}, {0x1.350000ca66756p+0, 0x1.57f82228b82bdp-54},  {0x1.3700011fbf721p+0, 0x1.000bac40dd5ccp-55},
                {0x1.38ffff9592fb9p+0, -0x1.43f9d2db2a751p-54}, {0x1.3b00004ddd242p+0, 0x1.57f6b707638e1p-55},  {0x1.3cffff5b2c957p+0, 0x1.a023a10bf1231p-56},
                {0x1.3efffeab0b418p+0, 0x1.87f6d66b152bp-54},   {0x1.410001532aff4p+0, 0x1.7f8375f198524p-57},  {0x1.4300017478b29p+0, 0x1.301e672dc5143p-55},
                {0x1.44fffe795b463p+0, 0x1.9ff69b8b2895ap-55},  {0x1.46fffe80475ep+0, -0x1.5c0b19bc2f254p-54},  {0x1.48fffef6fc1e7p+0, 0x1.b4009f23a2a72p-54},
                {0x1.4afffe5bea704p+0, -0x1.4ffb7bf0d7d45p-54}, {0x1.4d000171027dep+0, -0x1.9c06471dc6a3dp-54}, {0x1.4f0000ff03ee2p+0, 0x1.77f890b85531cp-54},
                {0x1.5100012dc4bd1p+0, 0x1.004657166a436p-57},  {0x1.530001605277ap+0, -0x1.6bfcece233209p-54}, {0x1.54fffecdb704cp+0, -0x1.902720505a1d7p-55},
                {0x1.56fffef5f54a9p+0, 0x1.bbfe60ec96412p-54},  {0x1.5900017e61012p+0, 0x1.87ec581afef9p-55},   {0x1.5b00003c93e92p+0, -0x1.f41080abf0ccp-54},
                {0x1.5d0001d4919bcp+0, -0x1.8812afb254729p-54}, {0x1.5efffe7b87a89p+0, -0x1.47eb780ed6904p-54},
                },
};
}  // namespace _log_data
using _log_data::__log_data;

namespace _log2_data {
/*
 * Data for log2.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr log2_data __log2_data = {
    .invln2hi = 0x1.7154765200000p+0,
    .invln2lo = 0x1.705fc2eefa200p-33,
    .poly1 =
        {
                -0x1.71547652b82fep-1,
                0x1.ec709dc3a03f7p-2, -0x1.71547652b7c3fp-2,
                0x1.2776c50f05be4p-2, -0x1.ec709dd768fe5p-3,
                0x1.a61761ec4e736p-3, -0x1.7153fbc64a79bp-3,
                0x1.484d154f01b4ap-3, -0x1.289e4a72c383cp-3,
                0x1.0b32f285aee66p-3, },
    .poly =
        {
                -0x1.71547652b8339p-1,
                0x1.ec709dc3a04bep-2, -0x1.7154764702ffbp-2,
                0x1.2776c50034c48p-2, -0x1.ec7b328ea92bcp-3,
                0x1.a6225e117f92ep-3, },
    .tab =
        {
                {0x1.724286bb1acf8p+0, -0x1.1095feecdb000p-1}, {0x1.6e1f766d2cca1p+0, -0x1.08494bd76d000p-1}, {0x1.6a13d0e30d48ap+0, -0x1.00143aee8f800p-1},
                {0x1.661ec32d06c85p+0, -0x1.efec5360b4000p-2}, {0x1.623fa951198f8p+0, -0x1.dfdd91ab7e000p-2}, {0x1.5e75ba4cf026cp+0, -0x1.cffae0cc79000p-2},
                {0x1.5ac055a214fb8p+0, -0x1.c043811fda000p-2}, {0x1.571ed0f166e1ep+0, -0x1.b0b67323ae000p-2}, {0x1.53909590bf835p+0, -0x1.a152f5a2db000p-2},
                {0x1.5014fed61adddp+0, -0x1.9217f5af86000p-2}, {0x1.4cab88e487bd0p+0, -0x1.8304db0719000p-2}, {0x1.49539b4334feep+0, -0x1.74189f9a9e000p-2},
                {0x1.460cbdfafd569p+0, -0x1.6552bb5199000p-2}, {0x1.42d664ee4b953p+0, -0x1.56b23a29b1000p-2}, {0x1.3fb01111dd8a6p+0, -0x1.483650f5fa000p-2},
                {0x1.3c995b70c5836p+0, -0x1.39de937f6a000p-2}, {0x1.3991c4ab6fd4ap+0, -0x1.2baa1538d6000p-2}, {0x1.3698e0ce099b5p+0, -0x1.1d98340ca4000p-2},
                {0x1.33ae48213e7b2p+0, -0x1.0fa853a40e000p-2}, {0x1.30d191985bdb1p+0, -0x1.01d9c32e73000p-2}, {0x1.2e025cab271d7p+0, -0x1.e857da2fa6000p-3},
                {0x1.2b404cf13cd82p+0, -0x1.cd3c8633d8000p-3}, {0x1.288b02c7ccb50p+0, -0x1.b26034c14a000p-3}, {0x1.25e2263944de5p+0, -0x1.97c1c2f4fe000p-3},
                {0x1.234563d8615b1p+0, -0x1.7d6023f800000p-3}, {0x1.20b46e33eaf38p+0, -0x1.633a71a05e000p-3}, {0x1.1e2eefdcda3ddp+0, -0x1.494f5e9570000p-3},
                {0x1.1bb4a580b3930p+0, -0x1.2f9e424e0a000p-3}, {0x1.19453847f2200p+0, -0x1.162595afdc000p-3}, {0x1.16e06c0d5d73cp+0, -0x1.f9c9a75bd8000p-4},
                {0x1.1485f47b7e4c2p+0, -0x1.c7b575bf9c000p-4}, {0x1.12358ad0085d1p+0, -0x1.960c60ff48000p-4}, {0x1.0fef00f532227p+0, -0x1.64ce247b60000p-4},
                {0x1.0db2077d03a8fp+0, -0x1.33f78b2014000p-4}, {0x1.0b7e6d65980d9p+0, -0x1.0387d1a42c000p-4}, {0x1.0953efe7b408dp+0, -0x1.a6f9208b50000p-5},
                {0x1.07325cac53b83p+0, -0x1.47a954f770000p-5}, {0x1.05197e40d1b5cp+0, -0x1.d23a8c50c0000p-6}, {0x1.03091c1208ea2p+0, -0x1.16a2629780000p-6},
                {0x1.0101025b37e21p+0, -0x1.720f8d8e80000p-8}, {0x1.fc07ef9caa76bp-1, 0x1.6fe53b1500000p-7},  {0x1.f4465d3f6f184p-1, 0x1.11ccce10f8000p-5},
                {0x1.ecc079f84107fp-1, 0x1.c4dfc8c8b8000p-5},  {0x1.e573a99975ae8p-1, 0x1.3aa321e574000p-4},  {0x1.de5d6f0bd3de6p-1, 0x1.918a0d08b8000p-4},
                {0x1.d77b681ff38b3p-1, 0x1.e72e9da044000p-4},  {0x1.d0cb5724de943p-1, 0x1.1dcd2507f6000p-3},  {0x1.ca4b2dc0e7563p-1, 0x1.476ab03dea000p-3},
                {0x1.c3f8ee8d6cb51p-1, 0x1.7074377e22000p-3},  {0x1.bdd2b4f020c4cp-1, 0x1.98ede8ba94000p-3},  {0x1.b7d6c006015cap-1, 0x1.c0db86ad2e000p-3},
                {0x1.b20366e2e338fp-1, 0x1.e840aafcee000p-3},  {0x1.ac57026295039p-1, 0x1.0790ab4678000p-2},  {0x1.a6d01bc2731ddp-1, 0x1.1ac056801c000p-2},
                {0x1.a16d3bc3ff18bp-1, 0x1.2db11d4fee000p-2},  {0x1.9c2d14967feadp-1, 0x1.406464ec58000p-2},  {0x1.970e4f47c9902p-1, 0x1.52dbe093af000p-2},
                {0x1.920fb3982bcf2p-1, 0x1.651902050d000p-2},  {0x1.8d30187f759f1p-1, 0x1.771d2cdeaf000p-2},  {0x1.886e5ebb9f66dp-1, 0x1.88e9c857d9000p-2},
                {0x1.83c97b658b994p-1, 0x1.9a80155e16000p-2},  {0x1.7f405ffc61022p-1, 0x1.abe186ed3d000p-2},  {0x1.7ad22181415cap-1, 0x1.bd0f2aea0e000p-2},
                {0x1.767dcf99eff8cp-1, 0x1.ce0a43dbf4000p-2},
                },
    .tab2 =
        {
                {0x1.6200012b90a8ep-1, 0x1.904ab0644b605p-55},  {0x1.66000045734a6p-1, 0x1.1ff9bea62f7a9p-57},  {0x1.69fffc325f2c5p-1, 0x1.27ecfcb3c90bap-55},
                {0x1.6e00038b95a04p-1, 0x1.8ff8856739326p-55},  {0x1.71fffe09994e3p-1, 0x1.afd40275f82b1p-55},  {0x1.7600015590e1p-1, -0x1.2fd75b4238341p-56},
                {0x1.7a00012655bd5p-1, 0x1.808e67c242b76p-56},  {0x1.7e0003259e9a6p-1, -0x1.208e426f622b7p-57}, {0x1.81fffedb4b2d2p-1, -0x1.402461ea5c92fp-55},
                {0x1.860002dfafcc3p-1, 0x1.df7f4a2f29a1fp-57},  {0x1.89ffff78c6b5p-1, -0x1.e0453094995fdp-55},  {0x1.8e00039671566p-1, -0x1.a04f3bec77b45p-55},
                {0x1.91fffe2bf1745p-1, -0x1.7fa34400e203cp-56}, {0x1.95fffcc5c9fd1p-1, -0x1.6ff8005a0695dp-56}, {0x1.9a0003bba4767p-1, 0x1.0f8c4c4ec7e03p-56},
                {0x1.9dfffe7b92da5p-1, 0x1.e7fd9478c4602p-55},  {0x1.a1fffd72efdafp-1, -0x1.a0c554dcdae7ep-57}, {0x1.a5fffde04ff95p-1, 0x1.67da98ce9b26bp-55},
                {0x1.a9fffca5e8d2bp-1, -0x1.284c9b54c13dep-55}, {0x1.adfffddad03eap-1, 0x1.812c8ea602e3cp-58},  {0x1.b1ffff10d3d4dp-1, -0x1.efaddad27789cp-55},
                {0x1.b5fffce21165ap-1, 0x1.3cb1719c61237p-58},  {0x1.b9fffd950e674p-1, 0x1.3f7d94194cep-56},    {0x1.be000139ca8afp-1, 0x1.50ac4215d9bcp-56},
                {0x1.c20005b46df99p-1, 0x1.beea653e9c1c9p-57},  {0x1.c600040b9f7aep-1, -0x1.c079f274a70d6p-56}, {0x1.ca0006255fd8ap-1, -0x1.a0b4076e84c1fp-56},
                {0x1.cdfffd94c095dp-1, 0x1.8f933f99ab5d7p-55},  {0x1.d1ffff975d6cfp-1, -0x1.82c08665fe1bep-58}, {0x1.d5fffa2561c93p-1, -0x1.b04289bd295f3p-56},
                {0x1.d9fff9d228b0cp-1, 0x1.70251340fa236p-55},  {0x1.de00065bc7e16p-1, -0x1.5011e16a4d80cp-56}, {0x1.e200002f64791p-1, 0x1.9802f09ef62ep-55},
                {0x1.e600057d7a6d8p-1, -0x1.e0b75580cf7fap-56}, {0x1.ea00027edc00cp-1, -0x1.c848309459811p-55}, {0x1.ee0006cf5cb7cp-1, -0x1.f8027951576f4p-55},
                {0x1.f2000782b7dccp-1, -0x1.f81d97274538fp-55}, {0x1.f6000260c450ap-1, -0x1.071002727ffdcp-59}, {0x1.f9fffe88cd533p-1, -0x1.81bdce1fda8bp-58},
                {0x1.fdfffd50f8689p-1, 0x1.7f91acb918e6ep-55},  {0x1.0200004292367p+0, 0x1.b7ff365324681p-54},  {0x1.05fffe3e3d668p+0, 0x1.6fa08ddae957bp-55},
                {0x1.0a0000a85a757p+0, -0x1.7e2de80d3fb91p-58}, {0x1.0e0001a5f3fccp+0, -0x1.1823305c5f014p-54}, {0x1.11ffff8afbaf5p+0, -0x1.bfabb6680bac2p-55},
                {0x1.15fffe54d91adp+0, -0x1.d7f121737e7efp-54}, {0x1.1a00011ac36e1p+0, 0x1.c000a0516f5ffp-54},  {0x1.1e00019c84248p+0, -0x1.082fbe4da5dap-54},
                {0x1.220000ffe5e6ep+0, -0x1.8fdd04c9cfb43p-55}, {0x1.26000269fd891p+0, 0x1.cfe2a7994d182p-55},  {0x1.2a00029a6e6dap+0, -0x1.00273715e8bc5p-56},
                {0x1.2dfffe0293e39p+0, 0x1.b7c39dab2a6f9p-54},  {0x1.31ffff7dcf082p+0, 0x1.df1336edc5254p-56},  {0x1.35ffff05a8b6p+0, -0x1.e03564ccd31ebp-54},
                {0x1.3a0002e0eaeccp+0, 0x1.5f0e74bd3a477p-56},  {0x1.3e000043bb236p+0, 0x1.c7dcb149d8833p-54},  {0x1.4200002d187ffp+0, 0x1.e08afcf2d3d28p-56},
                {0x1.460000d387cb1p+0, 0x1.20837856599a6p-55},  {0x1.4a00004569f89p+0, -0x1.9fa5c904fbcd2p-55}, {0x1.4e000043543f3p+0, -0x1.81125ed175329p-56},
                {0x1.51fffcc027f0fp+0, 0x1.883d8847754dcp-54},  {0x1.55ffffd87b36fp+0, -0x1.709e731d02807p-55}, {0x1.59ffff21df7bap+0, 0x1.7f79f68727b02p-55},
                {0x1.5dfffebfc3481p+0, -0x1.180902e30e93ep-54},
                },
};
}  // namespace _log2_data
using _log2_data::__log2_data;

namespace _logf_data {
/*
 * Data definition for logf.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr logf_data __logf_data = {
    .tab =
        {
              {0x1.661ec79f8f3bep+0, -0x1.57bf7808caadep-2},
              {0x1.571ed4aaf883dp+0, -0x1.2bef0a7c06ddbp-2},
              {0x1.49539f0f010bp+0, -0x1.01eae7f513a67p-2},
              {0x1.3c995b0b80385p+0, -0x1.b31d8a68224e9p-3},
              {0x1.30d190c8864a5p+0, -0x1.6574f0ac07758p-3},
              {0x1.25e227b0b8eap+0, -0x1.1aa2bc79c81p-3},
              {0x1.1bb4a4a1a343fp+0, -0x1.a4e76ce8c0e5ep-4},
              {0x1.12358f08ae5bap+0, -0x1.1973c5a611cccp-4},
              {0x1.0953f419900a7p+0, -0x1.252f438e10c1ep-5},
              {0x1p+0, 0x0p+0},
              {0x1.e608cfd9a47acp-1, 0x1.aa5aa5df25984p-5},
              {0x1.ca4b31f026aap-1, 0x1.c5e53aa362eb4p-4},
              {0x1.b2036576afce6p-1, 0x1.526e57720db08p-3},
              {0x1.9c2d163a1aa2dp-1, 0x1.bc2860d22477p-3},
              {0x1.886e6037841edp-1, 0x1.1058bc8a07ee1p-2},
              {0x1.767dcf5534862p-1, 0x1.4043057b6ee09p-2},
              },
    .ln2 = 0x1.62e42fefa39efp-1,
    .poly = {
              -0x1.00ea348b88334p-2,
              0x1.5575b0be00b6ap-2, -0x1.ffffef20a4123p-2,
              }
};
}  // namespace _logf_data
using _logf_data::__logf_data;

namespace _log2f_data {
/*
 * Data definition for log2f.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr log2f_data __log2f_data = {
    .tab =
        {
              {0x1.661ec79f8f3bep+0, -0x1.efec65b963019p-2},
              {0x1.571ed4aaf883dp+0, -0x1.b0b6832d4fca4p-2},
              {0x1.49539f0f010bp+0, -0x1.7418b0a1fb77bp-2},
              {0x1.3c995b0b80385p+0, -0x1.39de91a6dcf7bp-2},
              {0x1.30d190c8864a5p+0, -0x1.01d9bf3f2b631p-2},
              {0x1.25e227b0b8eap+0, -0x1.97c1d1b3b7afp-3},
              {0x1.1bb4a4a1a343fp+0, -0x1.2f9e393af3c9fp-3},
              {0x1.12358f08ae5bap+0, -0x1.960cbbf788d5cp-4},
              {0x1.0953f419900a7p+0, -0x1.a6f9db6475fcep-5},
              {0x1p+0, 0x0p+0},
              {0x1.e608cfd9a47acp-1, 0x1.338ca9f24f53dp-4},
              {0x1.ca4b31f026aap-1, 0x1.476a9543891bap-3},
              {0x1.b2036576afce6p-1, 0x1.e840b4ac4e4d2p-3},
              {0x1.9c2d163a1aa2dp-1, 0x1.40645f0c6651cp-2},
              {0x1.886e6037841edp-1, 0x1.88e9c2c1b9ff8p-2},
              {0x1.767dcf5534862p-1, 0x1.ce0a44eb17bccp-2},
              },
    .poly = {
              -0x1.712b6f70a7e4dp-2,
              0x1.ecabf496832ep-2, -0x1.715479ffae3dep-1,
              0x1.715475f35c8b8p0, }
};
}  // namespace _log2f_data
using _log2f_data::__log2f_data;

namespace _pow_data {
/*
 * Data for the log part of pow.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr pow_log_data __pow_log_data = {
    .ln2hi = 0x1.62e42fefa3800p-1,
    .ln2lo = 0x1.ef35793c76730p-45,
    .poly =
        {
               -0x1p-1,
               0x1.555555555556p-2 * -2,
               -0x1.0000000000006p-2 * -2,
               0x1.999999959554ep-3 * 4,
               -0x1.555555529a47ap-3 * 4,
               0x1.2495b9b4845e9p-3 * -8,
               -0x1.0002b8b263fc3p-3 * -8,
               },
    .tab =
        {
               {0x1.6a00000000000p+0, 0, -0x1.62c82f2b9c800p-2, 0x1.ab42428375680p-48},  {0x1.6800000000000p+0, 0, -0x1.5d1bdbf580800p-2, -0x1.ca508d8e0f720p-46},
               {0x1.6600000000000p+0, 0, -0x1.5767717455800p-2, -0x1.362a4d5b6506dp-45}, {0x1.6400000000000p+0, 0, -0x1.51aad872df800p-2, -0x1.684e49eb067d5p-49},
               {0x1.6200000000000p+0, 0, -0x1.4be5f95777800p-2, -0x1.41b6993293ee0p-47}, {0x1.6000000000000p+0, 0, -0x1.4618bc21c6000p-2, 0x1.3d82f484c84ccp-46},
               {0x1.5e00000000000p+0, 0, -0x1.404308686a800p-2, 0x1.c42f3ed820b3ap-50},  {0x1.5c00000000000p+0, 0, -0x1.3a64c55694800p-2, 0x1.0b1c686519460p-45},
               {0x1.5a00000000000p+0, 0, -0x1.347dd9a988000p-2, 0x1.5594dd4c58092p-45},  {0x1.5800000000000p+0, 0, -0x1.2e8e2bae12000p-2, 0x1.67b1e99b72bd8p-45},
               {0x1.5600000000000p+0, 0, -0x1.2895a13de8800p-2, 0x1.5ca14b6cfb03fp-46},  {0x1.5600000000000p+0, 0, -0x1.2895a13de8800p-2, 0x1.5ca14b6cfb03fp-46},
               {0x1.5400000000000p+0, 0, -0x1.22941fbcf7800p-2, -0x1.65a242853da76p-46}, {0x1.5200000000000p+0, 0, -0x1.1c898c1699800p-2, -0x1.fafbc68e75404p-46},
               {0x1.5000000000000p+0, 0, -0x1.1675cababa800p-2, 0x1.f1fc63382a8f0p-46},  {0x1.4e00000000000p+0, 0, -0x1.1058bf9ae4800p-2, -0x1.6a8c4fd055a66p-45},
               {0x1.4c00000000000p+0, 0, -0x1.0a324e2739000p-2, -0x1.c6bee7ef4030ep-47}, {0x1.4a00000000000p+0, 0, -0x1.0402594b4d000p-2, -0x1.036b89ef42d7fp-48},
               {0x1.4a00000000000p+0, 0, -0x1.0402594b4d000p-2, -0x1.036b89ef42d7fp-48}, {0x1.4800000000000p+0, 0, -0x1.fb9186d5e4000p-3, 0x1.d572aab993c87p-47},
               {0x1.4600000000000p+0, 0, -0x1.ef0adcbdc6000p-3, 0x1.b26b79c86af24p-45},  {0x1.4400000000000p+0, 0, -0x1.e27076e2af000p-3, -0x1.72f4f543fff10p-46},
               {0x1.4200000000000p+0, 0, -0x1.d5c216b4fc000p-3, 0x1.1ba91bbca681bp-45},  {0x1.4000000000000p+0, 0, -0x1.c8ff7c79aa000p-3, 0x1.7794f689f8434p-45},
               {0x1.4000000000000p+0, 0, -0x1.c8ff7c79aa000p-3, 0x1.7794f689f8434p-45},  {0x1.3e00000000000p+0, 0, -0x1.bc286742d9000p-3, 0x1.94eb0318bb78fp-46},
               {0x1.3c00000000000p+0, 0, -0x1.af3c94e80c000p-3, 0x1.a4e633fcd9066p-52},  {0x1.3a00000000000p+0, 0, -0x1.a23bc1fe2b000p-3, -0x1.58c64dc46c1eap-45},
               {0x1.3a00000000000p+0, 0, -0x1.a23bc1fe2b000p-3, -0x1.58c64dc46c1eap-45}, {0x1.3800000000000p+0, 0, -0x1.9525a9cf45000p-3, -0x1.ad1d904c1d4e3p-45},
               {0x1.3600000000000p+0, 0, -0x1.87fa06520d000p-3, 0x1.bbdbf7fdbfa09p-45},  {0x1.3400000000000p+0, 0, -0x1.7ab890210e000p-3, 0x1.bdb9072534a58p-45},
               {0x1.3400000000000p+0, 0, -0x1.7ab890210e000p-3, 0x1.bdb9072534a58p-45},  {0x1.3200000000000p+0, 0, -0x1.6d60fe719d000p-3, -0x1.0e46aa3b2e266p-46},
               {0x1.3000000000000p+0, 0, -0x1.5ff3070a79000p-3, -0x1.e9e439f105039p-46}, {0x1.3000000000000p+0, 0, -0x1.5ff3070a79000p-3, -0x1.e9e439f105039p-46},
               {0x1.2e00000000000p+0, 0, -0x1.526e5e3a1b000p-3, -0x1.0de8b90075b8fp-45}, {0x1.2c00000000000p+0, 0, -0x1.44d2b6ccb8000p-3, 0x1.70cc16135783cp-46},
               {0x1.2c00000000000p+0, 0, -0x1.44d2b6ccb8000p-3, 0x1.70cc16135783cp-46},  {0x1.2a00000000000p+0, 0, -0x1.371fc201e9000p-3, 0x1.178864d27543ap-48},
               {0x1.2800000000000p+0, 0, -0x1.29552f81ff000p-3, -0x1.48d301771c408p-45}, {0x1.2600000000000p+0, 0, -0x1.1b72ad52f6000p-3, -0x1.e80a41811a396p-45},
               {0x1.2600000000000p+0, 0, -0x1.1b72ad52f6000p-3, -0x1.e80a41811a396p-45}, {0x1.2400000000000p+0, 0, -0x1.0d77e7cd09000p-3, 0x1.a699688e85bf4p-47},
               {0x1.2400000000000p+0, 0, -0x1.0d77e7cd09000p-3, 0x1.a699688e85bf4p-47},  {0x1.2200000000000p+0, 0, -0x1.fec9131dbe000p-4, -0x1.575545ca333f2p-45},
               {0x1.2000000000000p+0, 0, -0x1.e27076e2b0000p-4, 0x1.a342c2af0003cp-45},  {0x1.2000000000000p+0, 0, -0x1.e27076e2b0000p-4, 0x1.a342c2af0003cp-45},
               {0x1.1e00000000000p+0, 0, -0x1.c5e548f5bc000p-4, -0x1.d0c57585fbe06p-46}, {0x1.1c00000000000p+0, 0, -0x1.a926d3a4ae000p-4, 0x1.53935e85baac8p-45},
               {0x1.1c00000000000p+0, 0, -0x1.a926d3a4ae000p-4, 0x1.53935e85baac8p-45},  {0x1.1a00000000000p+0, 0, -0x1.8c345d631a000p-4, 0x1.37c294d2f5668p-46},
               {0x1.1a00000000000p+0, 0, -0x1.8c345d631a000p-4, 0x1.37c294d2f5668p-46},  {0x1.1800000000000p+0, 0, -0x1.6f0d28ae56000p-4, -0x1.69737c93373dap-45},
               {0x1.1600000000000p+0, 0, -0x1.51b073f062000p-4, 0x1.f025b61c65e57p-46},  {0x1.1600000000000p+0, 0, -0x1.51b073f062000p-4, 0x1.f025b61c65e57p-46},
               {0x1.1400000000000p+0, 0, -0x1.341d7961be000p-4, 0x1.c5edaccf913dfp-45},  {0x1.1400000000000p+0, 0, -0x1.341d7961be000p-4, 0x1.c5edaccf913dfp-45},
               {0x1.1200000000000p+0, 0, -0x1.16536eea38000p-4, 0x1.47c5e768fa309p-46},  {0x1.1000000000000p+0, 0, -0x1.f0a30c0118000p-5, 0x1.d599e83368e91p-45},
               {0x1.1000000000000p+0, 0, -0x1.f0a30c0118000p-5, 0x1.d599e83368e91p-45},  {0x1.0e00000000000p+0, 0, -0x1.b42dd71198000p-5, 0x1.c827ae5d6704cp-46},
               {0x1.0e00000000000p+0, 0, -0x1.b42dd71198000p-5, 0x1.c827ae5d6704cp-46},  {0x1.0c00000000000p+0, 0, -0x1.77458f632c000p-5, -0x1.cfc4634f2a1eep-45},
               {0x1.0c00000000000p+0, 0, -0x1.77458f632c000p-5, -0x1.cfc4634f2a1eep-45}, {0x1.0a00000000000p+0, 0, -0x1.39e87b9fec000p-5, 0x1.502b7f526feaap-48},
               {0x1.0a00000000000p+0, 0, -0x1.39e87b9fec000p-5, 0x1.502b7f526feaap-48},  {0x1.0800000000000p+0, 0, -0x1.f829b0e780000p-6, -0x1.980267c7e09e4p-45},
               {0x1.0800000000000p+0, 0, -0x1.f829b0e780000p-6, -0x1.980267c7e09e4p-45}, {0x1.0600000000000p+0, 0, -0x1.7b91b07d58000p-6, -0x1.88d5493faa639p-45},
               {0x1.0400000000000p+0, 0, -0x1.fc0a8b0fc0000p-7, -0x1.f1e7cf6d3a69cp-50}, {0x1.0400000000000p+0, 0, -0x1.fc0a8b0fc0000p-7, -0x1.f1e7cf6d3a69cp-50},
               {0x1.0200000000000p+0, 0, -0x1.fe02a6b100000p-8, -0x1.9e23f0dda40e4p-46}, {0x1.0200000000000p+0, 0, -0x1.fe02a6b100000p-8, -0x1.9e23f0dda40e4p-46},
               {0x1.0000000000000p+0, 0, 0x0.0000000000000p+0, 0x0.0000000000000p+0},    {0x1.0000000000000p+0, 0, 0x0.0000000000000p+0, 0x0.0000000000000p+0},
               {0x1.fc00000000000p-1, 0, 0x1.0101575890000p-7, -0x1.0c76b999d2be8p-46},  {0x1.f800000000000p-1, 0, 0x1.0205658938000p-6, -0x1.3dc5b06e2f7d2p-45},
               {0x1.f400000000000p-1, 0, 0x1.8492528c90000p-6, -0x1.aa0ba325a0c34p-45},  {0x1.f000000000000p-1, 0, 0x1.0415d89e74000p-5, 0x1.111c05cf1d753p-47},
               {0x1.ec00000000000p-1, 0, 0x1.466aed42e0000p-5, -0x1.c167375bdfd28p-45},  {0x1.e800000000000p-1, 0, 0x1.894aa149fc000p-5, -0x1.97995d05a267dp-46},
               {0x1.e400000000000p-1, 0, 0x1.ccb73cdddc000p-5, -0x1.a68f247d82807p-46},  {0x1.e200000000000p-1, 0, 0x1.eea31c006c000p-5, -0x1.e113e4fc93b7bp-47},
               {0x1.de00000000000p-1, 0, 0x1.1973bd1466000p-4, -0x1.5325d560d9e9bp-45},  {0x1.da00000000000p-1, 0, 0x1.3bdf5a7d1e000p-4, 0x1.cc85ea5db4ed7p-45},
               {0x1.d600000000000p-1, 0, 0x1.5e95a4d97a000p-4, -0x1.c69063c5d1d1ep-45},  {0x1.d400000000000p-1, 0, 0x1.700d30aeac000p-4, 0x1.c1e8da99ded32p-49},
               {0x1.d000000000000p-1, 0, 0x1.9335e5d594000p-4, 0x1.3115c3abd47dap-45},   {0x1.cc00000000000p-1, 0, 0x1.b6ac88dad6000p-4, -0x1.390802bf768e5p-46},
               {0x1.ca00000000000p-1, 0, 0x1.c885801bc4000p-4, 0x1.646d1c65aacd3p-45},   {0x1.c600000000000p-1, 0, 0x1.ec739830a2000p-4, -0x1.dc068afe645e0p-45},
               {0x1.c400000000000p-1, 0, 0x1.fe89139dbe000p-4, -0x1.534d64fa10afdp-45},  {0x1.c000000000000p-1, 0, 0x1.1178e8227e000p-3, 0x1.1ef78ce2d07f2p-45},
               {0x1.be00000000000p-1, 0, 0x1.1aa2b7e23f000p-3, 0x1.ca78e44389934p-45},   {0x1.ba00000000000p-1, 0, 0x1.2d1610c868000p-3, 0x1.39d6ccb81b4a1p-47},
               {0x1.b800000000000p-1, 0, 0x1.365fcb0159000p-3, 0x1.62fa8234b7289p-51},   {0x1.b400000000000p-1, 0, 0x1.4913d8333b000p-3, 0x1.5837954fdb678p-45},
               {0x1.b200000000000p-1, 0, 0x1.527e5e4a1b000p-3, 0x1.633e8e5697dc7p-45},   {0x1.ae00000000000p-1, 0, 0x1.6574ebe8c1000p-3, 0x1.9cf8b2c3c2e78p-46},
               {0x1.ac00000000000p-1, 0, 0x1.6f0128b757000p-3, -0x1.5118de59c21e1p-45},  {0x1.aa00000000000p-1, 0, 0x1.7898d85445000p-3, -0x1.c661070914305p-46},
               {0x1.a600000000000p-1, 0, 0x1.8beafeb390000p-3, -0x1.73d54aae92cd1p-47},  {0x1.a400000000000p-1, 0, 0x1.95a5adcf70000p-3, 0x1.7f22858a0ff6fp-47},
               {0x1.a000000000000p-1, 0, 0x1.a93ed3c8ae000p-3, -0x1.8724350562169p-45},  {0x1.9e00000000000p-1, 0, 0x1.b31d8575bd000p-3, -0x1.c358d4eace1aap-47},
               {0x1.9c00000000000p-1, 0, 0x1.bd087383be000p-3, -0x1.d4bc4595412b6p-45},  {0x1.9a00000000000p-1, 0, 0x1.c6ffbc6f01000p-3, -0x1.1ec72c5962bd2p-48},
               {0x1.9600000000000p-1, 0, 0x1.db13db0d49000p-3, -0x1.aff2af715b035p-45},  {0x1.9400000000000p-1, 0, 0x1.e530effe71000p-3, 0x1.212276041f430p-51},
               {0x1.9200000000000p-1, 0, 0x1.ef5ade4dd0000p-3, -0x1.a211565bb8e11p-51},  {0x1.9000000000000p-1, 0, 0x1.f991c6cb3b000p-3, 0x1.bcbecca0cdf30p-46},
               {0x1.8c00000000000p-1, 0, 0x1.07138604d5800p-2, 0x1.89cdb16ed4e91p-48},   {0x1.8a00000000000p-1, 0, 0x1.0c42d67616000p-2, 0x1.7188b163ceae9p-45},
               {0x1.8800000000000p-1, 0, 0x1.1178e8227e800p-2, -0x1.c210e63a5f01cp-45},  {0x1.8600000000000p-1, 0, 0x1.16b5ccbacf800p-2, 0x1.b9acdf7a51681p-45},
               {0x1.8400000000000p-1, 0, 0x1.1bf99635a6800p-2, 0x1.ca6ed5147bdb7p-45},   {0x1.8200000000000p-1, 0, 0x1.214456d0eb800p-2, 0x1.a87deba46baeap-47},
               {0x1.7e00000000000p-1, 0, 0x1.2bef07cdc9000p-2, 0x1.a9cfa4a5004f4p-45},   {0x1.7c00000000000p-1, 0, 0x1.314f1e1d36000p-2, -0x1.8e27ad3213cb8p-45},
               {0x1.7a00000000000p-1, 0, 0x1.36b6776be1000p-2, 0x1.16ecdb0f177c8p-46},   {0x1.7800000000000p-1, 0, 0x1.3c25277333000p-2, 0x1.83b54b606bd5cp-46},
               {0x1.7600000000000p-1, 0, 0x1.419b423d5e800p-2, 0x1.8e436ec90e09dp-47},   {0x1.7400000000000p-1, 0, 0x1.4718dc271c800p-2, -0x1.f27ce0967d675p-45},
               {0x1.7200000000000p-1, 0, 0x1.4c9e09e173000p-2, -0x1.e20891b0ad8a4p-45},  {0x1.7000000000000p-1, 0, 0x1.522ae0738a000p-2, 0x1.ebe708164c759p-45},
               {0x1.6e00000000000p-1, 0, 0x1.57bf753c8d000p-2, 0x1.fadedee5d40efp-46},   {0x1.6c00000000000p-1, 0, 0x1.5d5bddf596000p-2, -0x1.a0b2a08a465dcp-47},
               },
};
}  // namespace _pow_data
using _pow_data::__pow_log_data;

namespace _powf_data {
/*
 * Data definition for powf.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline constexpr powf_log2_data __powf_log2_data = {
    .tab =
        {
              {0x1.661ec79f8f3bep+0, -0x1.efec65b963019p-2 * ((double)(1 << 0))},
              {0x1.571ed4aaf883dp+0, -0x1.b0b6832d4fca4p-2 * ((double)(1 << 0))},
              {0x1.49539f0f010bp+0, -0x1.7418b0a1fb77bp-2 * ((double)(1 << 0))},
              {0x1.3c995b0b80385p+0, -0x1.39de91a6dcf7bp-2 * ((double)(1 << 0))},
              {0x1.30d190c8864a5p+0, -0x1.01d9bf3f2b631p-2 * ((double)(1 << 0))},
              {0x1.25e227b0b8eap+0, -0x1.97c1d1b3b7afp-3 * ((double)(1 << 0))},
              {0x1.1bb4a4a1a343fp+0, -0x1.2f9e393af3c9fp-3 * ((double)(1 << 0))},
              {0x1.12358f08ae5bap+0, -0x1.960cbbf788d5cp-4 * ((double)(1 << 0))},
              {0x1.0953f419900a7p+0, -0x1.a6f9db6475fcep-5 * ((double)(1 << 0))},
              {0x1p+0, 0x0p+0 * ((double)(1 << 0))},
              {0x1.e608cfd9a47acp-1, 0x1.338ca9f24f53dp-4 * ((double)(1 << 0))},
              {0x1.ca4b31f026aap-1, 0x1.476a9543891bap-3 * ((double)(1 << 0))},
              {0x1.b2036576afce6p-1, 0x1.e840b4ac4e4d2p-3 * ((double)(1 << 0))},
              {0x1.9c2d163a1aa2dp-1, 0x1.40645f0c6651cp-2 * ((double)(1 << 0))},
              {0x1.886e6037841edp-1, 0x1.88e9c2c1b9ff8p-2 * ((double)(1 << 0))},
              {0x1.767dcf5534862p-1, 0x1.ce0a44eb17bccp-2 * ((double)(1 << 0))},
              },
    .poly = {
              0x1.27616c9496e0bp-2 * ((double)(1 << 0)),
              -0x1.71969a075c67ap-2 * ((double)(1 << 0)),
              0x1.ec70a6ca7baddp-2 * ((double)(1 << 0)),
              -0x1.7154748bef6c8p-1 * ((double)(1 << 0)),
              0x1.71547652ab82bp0 * ((double)(1 << 0)),
              }
};
}  // namespace _powf_data
using _powf_data::__powf_log2_data;

namespace _sqrt_data {
inline constexpr uint32_t __rsqrt_tab[(uint32_t)(128)] = {
    0xb451, 0xb2f0, 0xb196, 0xb044, 0xaef9, 0xadb6, 0xac79, 0xab43, 0xaa14, 0xa8eb, 0xa7c8, 0xa6aa, 0xa592, 0xa480, 0xa373, 0xa26b, 0xa168, 0xa06a, 0x9f70,
    0x9e7b, 0x9d8a, 0x9c9d, 0x9bb5, 0x9ad1, 0x99f0, 0x9913, 0x983a, 0x9765, 0x9693, 0x95c4, 0x94f8, 0x9430, 0x936b, 0x92a9, 0x91ea, 0x912e, 0x9075, 0x8fbe,
    0x8f0a, 0x8e59, 0x8daa, 0x8cfe, 0x8c54, 0x8bac, 0x8b07, 0x8a64, 0x89c4, 0x8925, 0x8889, 0x87ee, 0x8756, 0x86c0, 0x862b, 0x8599, 0x8508, 0x8479, 0x83ec,
    0x8361, 0x82d8, 0x8250, 0x81c9, 0x8145, 0x80c2, 0x8040, 0xff02, 0xfd0e, 0xfb25, 0xf947, 0xf773, 0xf5aa, 0xf3ea, 0xf234, 0xf087, 0xeee3, 0xed47, 0xebb3,
    0xea27, 0xe8a3, 0xe727, 0xe5b2, 0xe443, 0xe2dc, 0xe17a, 0xe020, 0xdecb, 0xdd7d, 0xdc34, 0xdaf1, 0xd9b3, 0xd87b, 0xd748, 0xd61a, 0xd4f1, 0xd3cd, 0xd2ad,
    0xd192, 0xd07b, 0xcf69, 0xce5b, 0xcd51, 0xcc4a, 0xcb48, 0xca4a, 0xc94f, 0xc858, 0xc764, 0xc674, 0xc587, 0xc49d, 0xc3b7, 0xc2d4, 0xc1f4, 0xc116, 0xc03c,
    0xbf65, 0xbe90, 0xbdbe, 0xbcef, 0xbc23, 0xbb59, 0xba91, 0xb9cc, 0xb90a, 0xb84a, 0xb78c, 0xb6d0, 0xb617, 0xb560,
};
}
using _sqrt_data::__rsqrt_tab;

namespace _fabs {
inline double fabs(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  u &= -uint64_t(1ULL) / 2;
  return asdouble(u);
}
}  // namespace _fabs
using _fabs::fabs;

namespace _fabsf {
inline float fabsf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  u &= 0x7fffffff;
  return asfloat(u);
}
}  // namespace _fabsf
using _fabsf::fabsf;

namespace _copysign {
inline double copysign(double x, double y) restrict(cpu, amp) {
  uint64_t ux = asuint64(x), uy = asuint64(y);
  ux &= -uint64_t(1ULL) / 2;
  ux |= uy & uint64_t(1ULL) << 63;
  return asdouble(ux);
}
}  // namespace _copysign
using _copysign::copysign;

namespace _copysignf {
inline float copysignf(float x, float y) restrict(cpu, amp) {
  uint32_t ux = asuint(x), uy = asuint(y);
  ux &= 0x7fffffff;
  ux |= uy & 0x80000000;
  return asfloat(ux);
}
}  // namespace _copysignf
using _copysignf::copysignf;

namespace _scalbn {
inline double scalbn(double x, int n) restrict(cpu, amp) {
  uint64_t u;
  double_t y = x;
  if(n > 1023) {
    y *= 0x1p1023;
    n -= 1023;
    if(n > 1023) {
      y *= 0x1p1023;
      n -= 1023;
      if(n > 1023)
        n = 1023;
    }
  }
  else if(n < -1022) {
    y *= 0x1p-1022 * 0x1p53;
    n += 1022 - 53;
    if(n < -1022) {
      y *= 0x1p-1022 * 0x1p53;
      n += 1022 - 53;
      if(n < -1022)
        n = -1022;
    }
  }
  u = (uint64_t)(0x3ff + n) << 52;
  x = y * asdouble(u);
  return x;
}
}  // namespace _scalbn
using _scalbn::scalbn;

namespace _scalbnf {
inline float scalbnf(float x, int n) restrict(cpu, amp) {
  uint32_t u;
  float_t y = x;
  if(n > 127) {
    y *= 0x1p127f;
    n -= 127;
    if(n > 127) {
      y *= 0x1p127f;
      n -= 127;
      if(n > 127)
        n = 127;
    }
  }
  else if(n < -126) {
    y *= 0x1p-126f * 0x1p24f;
    n += 126 - 24;
    if(n < -126) {
      y *= 0x1p-126f * 0x1p24f;
      n += 126 - 24;
      if(n < -126)
        n = -126;
    }
  }
  u = (uint32_t)(0x7f + n) << 23;
  x = y * asfloat(u);
  return x;
}
}  // namespace _scalbnf
using _scalbnf::scalbnf;

namespace _floor {
inline constexpr double_t toint = 1 / 2.22044604925031308085e-16;
inline double floor(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  int e = u >> 52 & 0x7ff;
  double_t y;
  if(e >= 0x3ff + 52 || x == 0)
    return x;
  if(u >> 63)
    y = x - toint + toint - x;
  else
    y = x + toint - toint - x;
  if(e <= 0x3ff - 1) {
    ((void)(y));
    return u >> 63 ? -1 : 0;
  }
  if(y > 0)
    return x + y - 1;
  return x + y;
}
}  // namespace _floor
using _floor::floor;

namespace _floorf {
inline float floorf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  int e = (int)(u >> 23 & 0xff) - 0x7f;
  uint32_t m;
  if(e >= 23)
    return x;
  if(e >= 0) {
    m = 0x007fffff >> e;
    if((u & m) == 0)
      return x;
    ((void)(x + 0x1p120f));
    if(u >> 31)
      u += m;
    u &= ~m;
  }
  else {
    ((void)(x + 0x1p120f));
    if(u >> 31 == 0)
      u = 0;
    else if(u << 1)
      u = asuint(-1.0);
  }
  return asfloat(u);
}
}  // namespace _floorf
using _floorf::floorf;

namespace _ceil {
inline constexpr double_t toint = 1 / 2.22044604925031308085e-16;
inline double ceil(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  int e = u >> 52 & 0x7ff;
  double_t y;
  if(e >= 0x3ff + 52 || x == 0)
    return x;
  if(u >> 63)
    y = x - toint + toint - x;
  else
    y = x + toint - toint - x;
  if(e <= 0x3ff - 1) {
    ((void)(y));
    return u >> 63 ? -0.0 : 1;
  }
  if(y < 0)
    return x + y + 1;
  return x + y;
}
}  // namespace _ceil
using _ceil::ceil;

namespace _ceilf {
inline float ceilf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  int e = (int)(u >> 23 & 0xff) - 0x7f;
  uint32_t m;
  if(e >= 23)
    return x;
  if(e >= 0) {
    m = 0x007fffff >> e;
    if((u & m) == 0)
      return x;
    ((void)(x + 0x1p120f));
    if(u >> 31 == 0)
      u += m;
    u &= ~m;
  }
  else {
    ((void)(x + 0x1p120f));
    if(u >> 31)
      u = asuint(-0.0);
    else if(u << 1)
      u = asuint(1.0);
  }
  return asfloat(u);
}
}  // namespace _ceilf
using _ceilf::ceilf;

namespace _trunc {
inline double trunc(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  int e = (int)(u >> 52 & 0x7ff) - 0x3ff + 12;
  uint64_t m;
  if(e >= 52 + 12)
    return x;
  if(e < 12)
    e = 1;
  m = -uint64_t(1ULL) >> e;
  if((u & m) == 0)
    return x;
  ((void)(x + 0x1p120f));
  u &= ~m;
  return asdouble(u);
}
}  // namespace _trunc
using _trunc::trunc;

namespace _truncf {
inline float truncf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  int e = (int)(u >> 23 & 0xff) - 0x7f + 9;
  uint32_t m;
  if(e >= 23 + 9)
    return x;
  if(e < 9)
    e = 1;
  m = -1U >> e;
  if((u & m) == 0)
    return x;
  ((void)(x + 0x1p120f));
  u &= ~m;
  return asfloat(u);
}
}  // namespace _truncf
using _truncf::truncf;

namespace _round {
inline constexpr double_t toint = 1 / 2.22044604925031308085e-16;
inline double round(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  int e = u >> 52 & 0x7ff;
  double_t y;
  if(e >= 0x3ff + 52)
    return x;
  if(u >> 63)
    x = -x;
  if(e < 0x3ff - 1) {
    ((void)(x + toint));
    return 0 * asdouble(u);
  }
  y = x + toint - toint - x;
  if(y > 0.5)
    y = y + x - 1;
  else if(y <= -0.5)
    y = y + x + 1;
  else
    y = y + x;
  if(u >> 63)
    y = -y;
  return y;
}
}  // namespace _round
using _round::round;

namespace _roundf {
inline constexpr float_t toint = 1 / 1.1920928955078125e-07F;
inline float roundf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  int e = u >> 23 & 0xff;
  float_t y;
  if(e >= 0x7f + 23)
    return x;
  if(u >> 31)
    x = -x;
  if(e < 0x7f - 1) {
    ((void)(x + toint));
    return 0 * asfloat(u);
  }
  y = x + toint - toint - x;
  if(y > 0.5f)
    y = y + x - 1;
  else if(y <= -0.5f)
    y = y + x + 1;
  else
    y = y + x;
  if(u >> 31)
    y = -y;
  return y;
}
}  // namespace _roundf
using _roundf::roundf;

namespace _rint {
inline constexpr double_t toint = 1 / 2.22044604925031308085e-16;
inline double rint(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  int e = u >> 52 & 0x7ff;
  int s = u >> 63;
  double_t y;
  if(e >= 0x3ff + 52)
    return x;
  if(s)
    y = x - toint + toint;
  else
    y = x + toint - toint;
  if(y == 0)
    return s ? -0.0 : 0;
  return y;
}
}  // namespace _rint
using _rint::rint;

namespace _rintf {
inline constexpr float_t toint = 1 / 1.1920928955078125e-07F;
inline float rintf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  int e = u >> 23 & 0xff;
  int s = u >> 31;
  float_t y;
  if(e >= 0x7f + 23)
    return x;
  if(s)
    y = x - toint + toint;
  else
    y = x + toint - toint;
  if(y == 0)
    return s ? -0.0f : 0.0f;
  return y;
}
}  // namespace _rintf
using _rintf::rintf;

namespace _frexp {
inline double frexp(double x, int* e) restrict(cpu, amp) {
  uint64_t y = asuint64(x);
  int ee = y >> 52 & 0x7ff;
  if(! ee) {
    if(! x) {
      *e = 0;
      return x;
    }
    y = asuint64(x * 0x1p64);
    ee = (y >> 52 & 0x7ff) - 64;
  }
  else if(ee == 0x7ff) {
    return x;
  }
  *e = ee - 0x3fe;
  y &= uint64_t(0x800fffffffffffffULL);
  y |= uint64_t(0x3fe0000000000000ULL);
  return asdouble(y);
}
}  // namespace _frexp
using _frexp::frexp;

namespace _frexpf {
inline float frexpf(float x, int* e) restrict(cpu, amp) {
  uint32_t y = asuint(x);
  int ee = y >> 23 & 0xff;
  if(! ee) {
    if(! x) {
      *e = 0;
      return x;
    }
    y = asuint(x * 0x1p64);
    ee = (y >> 23 & 0xff) - 64;
  }
  else if(ee == 0xff) {
    return x;
  }
  *e = ee - 0x7e;
  y &= 0x807ffffful;
  y |= 0x3f000000ul;
  return asfloat(y);
}
}  // namespace _frexpf
using _frexpf::frexpf;

namespace _modf {
inline double modf(double x, double* iptr) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  uint64_t mask;
  int e = (int)(u >> 52 & 0x7ff) - 0x3ff;
  if(e >= 52) {
    *iptr = x;
    if(e == 0x400 && u << 12 != 0)
      return x;
    u &= uint64_t(1ULL) << 63;
    return asdouble(u);
  }
  if(e < 0) {
    u &= uint64_t(1ULL) << 63;
    *iptr = asdouble(u);
    return x;
  }
  mask = -uint64_t(1ULL) >> 12 >> e;
  if((u & mask) == 0) {
    *iptr = x;
    u &= uint64_t(1ULL) << 63;
    return asdouble(u);
  }
  u &= ~mask;
  *iptr = asdouble(u);
  return x - asdouble(u);
}
}  // namespace _modf
using _modf::modf;

namespace _modff {
inline float modff(float x, float* iptr) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t mask;
  int e = (int)(u >> 23 & 0xff) - 0x7f;
  if(e >= 23) {
    *iptr = x;
    if(e == 0x80 && u << 9 != 0) {
      return x;
    }
    u &= 0x80000000;
    return asfloat(u);
  }
  if(e < 0) {
    u &= 0x80000000;
    *iptr = asfloat(u);
    return x;
  }
  mask = 0x007fffff >> e;
  if((u & mask) == 0) {
    *iptr = x;
    u &= 0x80000000;
    return asfloat(u);
  }
  u &= ~mask;
  *iptr = asfloat(u);
  return x - asfloat(u);
}
}  // namespace _modff
using _modff::modff;

namespace _ilogb {
inline int ilogb(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  uint64_t i = u;
  int e = i >> 52 & 0x7ff;
  if(! e) {
    i <<= 12;
    if(i == 0) {
      ((void)(0 / 0.0f));
      return (-1 - 0x7fffffff);
    }
    for(e = -0x3ff; i >> 63 == 0; e--, i <<= 1)
      ;
    return e;
  }
  if(e == 0x7ff) {
    ((void)(0 / 0.0f));
    return i << 12 ? 0x7fffffff : 0x7fffffff;
  }
  return e - 0x3ff;
}
}  // namespace _ilogb
using _ilogb::ilogb;

namespace _ilogbf {
inline int ilogbf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t i = u;
  int e = i >> 23 & 0xff;
  if(! e) {
    i <<= 9;
    if(i == 0) {
      ((void)(0 / 0.0f));
      return (-1 - 0x7fffffff);
    }
    for(e = -0x7f; i >> 31 == 0; e--, i <<= 1)
      ;
    return e;
  }
  if(e == 0xff) {
    ((void)(0 / 0.0f));
    return i << 9 ? 0x7fffffff : 0x7fffffff;
  }
  return e - 0x7f;
}
}  // namespace _ilogbf
using _ilogbf::ilogbf;

namespace _logb {
inline double logb(double x) restrict(cpu, amp) {
  if(! __isfinite(x))
    return x * x;
  if(x == 0)
    return -1 / (x * x);
  return ilogb(x);
}
}  // namespace _logb
using _logb::logb;

namespace _logbf {
inline float logbf(float x) restrict(cpu, amp) {
  if(! __isfinite(x))
    return x * x;
  if(x == 0)
    return -1 / (x * x);
  return ilogbf(x);
}
}  // namespace _logbf
using _logbf::logbf;

namespace _nextafter {
inline double nextafter(double x, double y) restrict(cpu, amp) {
  uint64_t ux = asuint64(x), uy = asuint64(y);
  uint64_t ax, ay;
  int e;
  if(__isnan(x) || __isnan(y))
    return x + y;
  if(ux == uy)
    return y;
  ax = ux & -uint64_t(1ULL) / 2;
  ay = uy & -uint64_t(1ULL) / 2;
  if(ax == 0) {
    if(ay == 0)
      return y;
    ux = (uy & uint64_t(1ULL) << 63) | 1;
  }
  else if(ax > ay || ((ux ^ uy) & uint64_t(1ULL) << 63))
    ux--;
  else
    ux++;
  e = ux >> 52 & 0x7ff;
  if(e == 0x7ff)
    ((void)(x + x));
  if(e == 0)
    ((void)(x * x + asdouble(ux) * asdouble(ux)));
  return asdouble(ux);
}
}  // namespace _nextafter
using _nextafter::nextafter;

namespace _nextafterf {
inline float nextafterf(float x, float y) restrict(cpu, amp) {
  uint32_t ux = asuint(x), uy = asuint(y);
  uint32_t ax, ay, e;
  if(__isnan(x) || __isnan(y))
    return x + y;
  if(ux == uy)
    return y;
  ax = ux & 0x7fffffff;
  ay = uy & 0x7fffffff;
  if(ax == 0) {
    if(ay == 0)
      return y;
    ux = (uy & 0x80000000) | 1;
  }
  else if(ax > ay || ((ux ^ uy) & 0x80000000))
    ux--;
  else
    ux++;
  e = ux & 0x7f800000;
  if(e == 0x7f800000)
    ((void)(x + x));
  if(e == 0)
    ((void)(x * x + asfloat(ux) * asfloat(ux)));
  return asfloat(ux);
}
}  // namespace _nextafterf
using _nextafterf::nextafterf;

namespace _fmod {
inline double fmod(double x, double y) restrict(cpu, amp) {
  uint64_t ux = asuint64(x), uy = asuint64(y);
  int ex = ux >> 52 & 0x7ff;
  int ey = uy >> 52 & 0x7ff;
  int sx = ux >> 63;
  uint64_t i;
  uint64_t uxi = ux;
  if(__keep_branch(uy << 1 == 0 || __isnan(y) || ex == 0x7ff))
    return (x * y) / (x * y);
  if(uxi << 1 <= uy << 1) {
    if(uxi << 1 == uy << 1)
      return 0 * x;
    return x;
  }
  if(! ex) {
    for(i = uxi << 12; i >> 63 == 0; ex--, i <<= 1)
      ;
    uxi <<= -ex + 1;
  }
  else {
    uxi &= -uint64_t(1ULL) >> 12;
    uxi |= uint64_t(1ULL) << 52;
  }
  if(! ey) {
    for(i = uy << 12; i >> 63 == 0; ey--, i <<= 1)
      ;
    uy <<= -ey + 1;
  }
  else {
    uy &= -uint64_t(1ULL) >> 12;
    uy |= uint64_t(1ULL) << 52;
  }
  for(; ex > ey; ex--) {
    i = uxi - uy;
    if(i >> 63 == 0) {
      if(i == 0)
        return 0 * x;
      uxi = i;
    }
    uxi <<= 1;
  }
  i = uxi - uy;
  if(i >> 63 == 0) {
    if(i == 0)
      return 0 * x;
    uxi = i;
  }
  for(; uxi >> 52 == 0; uxi <<= 1, ex--)
    ;
  if(ex > 0) {
    uxi -= uint64_t(1ULL) << 52;
    uxi |= (uint64_t)ex << 52;
  }
  else {
    uxi >>= -ex + 1;
  }
  uxi |= (uint64_t)sx << 63;
  ux = uxi;
  return asdouble(ux);
}
}  // namespace _fmod
using _fmod::fmod;

namespace _fmodf {
inline float fmodf(float x, float y) restrict(cpu, amp) {
  uint32_t ux = asuint(x), uy = asuint(y);
  int ex = ux >> 23 & 0xff;
  int ey = uy >> 23 & 0xff;
  uint32_t sx = ux & 0x80000000;
  uint32_t i;
  uint32_t uxi = ux;
  if(uy << 1 == 0 || __isnan(y) || ex == 0xff)
    return (x * y) / (x * y);
  if(uxi << 1 <= uy << 1) {
    if(uxi << 1 == uy << 1)
      return 0 * x;
    return x;
  }
  if(! ex) {
    for(i = uxi << 9; i >> 31 == 0; ex--, i <<= 1)
      ;
    uxi <<= -ex + 1;
  }
  else {
    uxi &= -1U >> 9;
    uxi |= 1U << 23;
  }
  if(! ey) {
    for(i = uy << 9; i >> 31 == 0; ey--, i <<= 1)
      ;
    uy <<= -ey + 1;
  }
  else {
    uy &= -1U >> 9;
    uy |= 1U << 23;
  }
  for(; ex > ey; ex--) {
    i = uxi - uy;
    if(i >> 31 == 0) {
      if(i == 0)
        return 0 * x;
      uxi = i;
    }
    uxi <<= 1;
  }
  i = uxi - uy;
  if(i >> 31 == 0) {
    if(i == 0)
      return 0 * x;
    uxi = i;
  }
  for(; uxi >> 23 == 0; uxi <<= 1, ex--)
    ;
  if(ex > 0) {
    uxi -= 1U << 23;
    uxi |= (uint32_t)ex << 23;
  }
  else {
    uxi >>= -ex + 1;
  }
  uxi |= sx;
  ux = uxi;
  return asfloat(ux);
}
}  // namespace _fmodf
using _fmodf::fmodf;

namespace _remquo {
inline double remquo(double x, double y, int* quo) restrict(cpu, amp) {
  uint64_t ux = asuint64(x), uy = asuint64(y);
  int ex = ux >> 52 & 0x7ff;
  int ey = uy >> 52 & 0x7ff;
  int sx = ux >> 63;
  int sy = uy >> 63;
  uint32_t q;
  uint64_t i;
  uint64_t uxi = ux;
  *quo = 0;
  if(uy << 1 == 0 || __isnan(y) || ex == 0x7ff)
    return (x * y) / (x * y);
  if(ux << 1 == 0)
    return x;
  if(! ex) {
    for(i = uxi << 12; i >> 63 == 0; ex--, i <<= 1)
      ;
    uxi <<= -ex + 1;
  }
  else {
    uxi &= -uint64_t(1ULL) >> 12;
    uxi |= uint64_t(1ULL) << 52;
  }
  if(! ey) {
    for(i = uy << 12; i >> 63 == 0; ey--, i <<= 1)
      ;
    uy <<= -ey + 1;
  }
  else {
    uy &= -uint64_t(1ULL) >> 12;
    uy |= uint64_t(1ULL) << 52;
  }
  q = 0;
  if(ex < ey && ex + 1 != ey)
    return x;
  if(ex >= ey) {
    for(; ex > ey; ex--) {
      i = uxi - uy;
      if(i >> 63 == 0) {
        uxi = i;
        q++;
      }
      uxi <<= 1;
      q <<= 1;
    }
    i = uxi - uy;
    if(i >> 63 == 0) {
      uxi = i;
      q++;
    }
    if(uxi == 0)
      ex = -60;
    else
      for(; uxi >> 52 == 0; uxi <<= 1, ex--)
        ;
  }
  if(ex > 0) {
    uxi -= uint64_t(1ULL) << 52;
    uxi |= (uint64_t)ex << 52;
  }
  else {
    uxi >>= -ex + 1;
  }
  ux = uxi;
  x = asdouble(ux);
  if(sy)
    y = -y;
  if(ex == ey || (ex + 1 == ey && (2 * x > y || (2 * x == y && q % 2)))) {
    x -= y;
    q++;
  }
  q &= 0x7fffffff;
  *quo = sx ^ sy ? -(int)q : (int)q;
  return sx ? -x : x;
}
}  // namespace _remquo
using _remquo::remquo;

namespace _remquof {
inline float remquof(float x, float y, int* quo) restrict(cpu, amp) {
  uint32_t ux = asuint(x), uy = asuint(y);
  int ex = ux >> 23 & 0xff;
  int ey = uy >> 23 & 0xff;
  int sx = ux >> 31;
  int sy = uy >> 31;
  uint32_t q;
  uint32_t i;
  uint32_t uxi = ux;
  *quo = 0;
  if(uy << 1 == 0 || __isnan(y) || ex == 0xff)
    return (x * y) / (x * y);
  if(ux << 1 == 0)
    return x;
  if(! ex) {
    for(i = uxi << 9; i >> 31 == 0; ex--, i <<= 1)
      ;
    uxi <<= -ex + 1;
  }
  else {
    uxi &= -1U >> 9;
    uxi |= 1U << 23;
  }
  if(! ey) {
    for(i = uy << 9; i >> 31 == 0; ey--, i <<= 1)
      ;
    uy <<= -ey + 1;
  }
  else {
    uy &= -1U >> 9;
    uy |= 1U << 23;
  }
  q = 0;
  if(ex < ey && ex + 1 != ey)
    return x;
  if(ex >= ey) {
    for(; ex > ey; ex--) {
      i = uxi - uy;
      if(i >> 31 == 0) {
        uxi = i;
        q++;
      }
      uxi <<= 1;
      q <<= 1;
    }
    i = uxi - uy;
    if(i >> 31 == 0) {
      uxi = i;
      q++;
    }
    if(uxi == 0)
      ex = -30;
    else
      for(; uxi >> 23 == 0; uxi <<= 1, ex--)
        ;
  }
  if(ex > 0) {
    uxi -= 1U << 23;
    uxi |= (uint32_t)ex << 23;
  }
  else {
    uxi >>= -ex + 1;
  }
  ux = uxi;
  x = asfloat(ux);
  if(sy)
    y = -y;
  if(ex == ey || (ex + 1 == ey && (2 * x > y || (2 * x == y && q % 2)))) {
    x -= y;
    q++;
  }
  q &= 0x7fffffff;
  *quo = sx ^ sy ? -(int)q : (int)q;
  return sx ? -x : x;
}
}  // namespace _remquof
using _remquof::remquof;

namespace _remainder {
inline double remainder(double x, double y) restrict(cpu, amp) {
  int q;
  return remquo(x, y, &q);
};
}  // namespace _remainder
using _remainder::remainder;

namespace _remainderf {
inline float remainderf(float x, float y) restrict(cpu, amp) {
  int q;
  return remquof(x, y, &q);
};
}  // namespace _remainderf
using _remainderf::remainderf;

namespace _sqrt {
inline uint32_t mul32(uint32_t a, uint32_t b) restrict(cpu, amp) {
  return (uint64_t)a * b >> 32;
}
inline uint64_t mul64(uint64_t a, uint64_t b) restrict(cpu, amp) {
  uint64_t ahi = a >> 32;
  uint64_t alo = a & 0xffffffff;
  uint64_t bhi = b >> 32;
  uint64_t blo = b & 0xffffffff;
  return ahi * bhi + (ahi * blo >> 32) + (alo * bhi >> 32);
}
inline double sqrt(double x) restrict(cpu, amp) {
  uint64_t ix, top, m;
  ix = asuint64(x);
  top = ix >> 52;
  if((top - 0x001 >= 0x7ff - 0x001)) {
    if(ix * 2 == 0)
      return x;
    if(ix == uint64_t(0x7ff0000000000000ULL))
      return x;
    if(ix > uint64_t(0x7ff0000000000000ULL))
      return __math_invalid(x);
    ix = asuint64(x * 0x1p52);
    top = ix >> 52;
    top -= 52;
  }
  int even = top & 1;
  m = (ix << 11) | uint64_t(0x8000000000000000ULL);
  if(even)
    m >>= 1;
  top = (top + 0x3ff) >> 1;
  static constexpr uint64_t three = 0xc0000000;
  uint64_t r, s, d, u, i;
  i = (ix >> 46) % 128;
  r = (uint32_t)__rsqrt_tab[(uint32_t)(i)] << 16;
  s = mul32(m >> 32, r);
  d = mul32(s, r);
  u = three - d;
  r = mul32(r, u) << 1;
  s = mul32(s, u) << 1;
  d = mul32(s, r);
  u = three - d;
  r = mul32(r, u) << 1;
  r = r << 32;
  s = mul64(m, r);
  d = mul64(s, r);
  u = (three << 32) - d;
  s = mul64(s, u);
  s = (s - 2) >> 9;
  uint64_t d0, d1, d2;
  double y, t;
  d0 = (m << 42) - s * s;
  d1 = s - d0;
  d2 = d1 + s + 1;
  s += d1 >> 63;
  s &= uint64_t(0x000fffffffffffffULL);
  s |= top << 52;
  y = asdouble(s);
  if(1) {
    uint64_t tiny = (d2 == 0) ? uint64_t(0) : uint64_t(0x0010000000000000ULL);
    tiny |= (d1 ^ d2) & uint64_t(0x8000000000000000ULL);
    t = asdouble(tiny);
    y = eval_as_double(y + t);
  }
  return y;
}
}  // namespace _sqrt
using _sqrt::sqrt;

namespace _sqrtf {
inline uint32_t mul32(uint32_t a, uint32_t b) restrict(cpu, amp) {
  return (uint64_t)a * b >> 32;
}
inline float sqrtf(float x) restrict(cpu, amp) {
  uint32_t ix, m, m1, m0, even, ey;
  ix = asuint(x);
  if((ix - 0x00800000 >= 0x7f800000 - 0x00800000)) {
    if(ix * 2 == 0)
      return x;
    if(ix == 0x7f800000)
      return x;
    if(ix > 0x7f800000)
      return __math_invalidf(x);
    ix = asuint(x * 0x1p23f);
    ix -= 23 << 23;
  }
  even = ix & 0x00800000;
  m1 = (ix << 8) | 0x80000000;
  m0 = (ix << 7) & 0x7fffffff;
  m = even ? m0 : m1;
  ey = ix >> 1;
  ey += 0x3f800000 >> 1;
  ey &= 0x7f800000;
  static constexpr uint32_t three = 0xc0000000;
  uint32_t r, s, d, u, i;
  i = (ix >> 17) % 128;
  r = (uint32_t)__rsqrt_tab[(uint32_t)(i)] << 16;
  s = mul32(m, r);
  d = mul32(s, r);
  u = three - d;
  r = mul32(r, u) << 1;
  s = mul32(s, u) << 1;
  d = mul32(s, r);
  u = three - d;
  s = mul32(s, u);
  s = (s - 1) >> 6;
  uint32_t d0, d1, d2;
  float y, t;
  d0 = (m << 16) - s * s;
  d1 = s - d0;
  d2 = d1 + s + 1;
  s += d1 >> 31;
  s &= 0x007fffff;
  s |= ey;
  y = asfloat(s);
  if(1) {
    uint32_t tiny = (d2 == 0) ? 0 : 0x01000000;
    tiny |= (d1 ^ d2) & 0x80000000;
    t = asfloat(tiny);
    y = eval_as_float(y + t);
  }
  return y;
}
}  // namespace _sqrtf
using _sqrtf::sqrtf;

namespace _hypot {
inline void sq(double_t* hi, double_t* lo, double x) restrict(cpu, amp) {
  double_t xh, xl, xc;
  xc = (double_t)x * (0x1p27 + 1);
  xh = x - xc + xc;
  xl = x - xh;
  *hi = (double_t)x * x;
  *lo = xh * xh - *hi + 2 * xh * xl + xl * xl;
}
inline double hypot(double x, double y) restrict(cpu, amp) {
  uint64_t ux = asuint64(x), uy = asuint64(y), ut;
  int ex, ey;
  double_t hx, lx, hy, ly, z;
  ux &= -uint64_t(1ULL) >> 1;
  uy &= -uint64_t(1ULL) >> 1;
  if(ux < uy) {
    ut = ux;
    ux = uy;
    uy = ut;
  }
  ex = ux >> 52;
  ey = uy >> 52;
  x = asdouble(ux);
  y = asdouble(uy);
  if(ey == 0x7ff)
    return y;
  if(ex == 0x7ff || uy == 0)
    return x;
  if(ex - ey > 64)
    return x + y;
  z = 1;
  if(ex > 0x3ff + 510) {
    z = 0x1p700;
    x *= 0x1p-700;
    y *= 0x1p-700;
  }
  else if(ey < 0x3ff - 450) {
    z = 0x1p-700;
    x *= 0x1p700;
    y *= 0x1p700;
  }
  sq(&hx, &lx, x);
  sq(&hy, &ly, y);
  return z * sqrt(ly + lx + hy + hx);
}
}  // namespace _hypot
using _hypot::hypot;

namespace _hypotf {
inline float hypotf(float x, float y) restrict(cpu, amp) {
  uint32_t ux = asuint(x), uy = asuint(y), ut;
  float_t z;
  ux &= -1U >> 1;
  uy &= -1U >> 1;
  if(ux < uy) {
    ut = ux;
    ux = uy;
    uy = ut;
  }
  x = asfloat(ux);
  y = asfloat(uy);
  if(uy == 0xff << 23)
    return y;
  if(ux >= 0xff << 23 || uy == 0 || ux - uy >= 25 << 23)
    return x + y;
  z = 1;
  if(ux >= (0x7f + 60) << 23) {
    z = 0x1p90f;
    x *= 0x1p-90f;
    y *= 0x1p-90f;
  }
  else if(uy < (0x7f - 60) << 23) {
    z = 0x1p-90f;
    x *= 0x1p90f;
    y *= 0x1p90f;
  }
  return z * sqrtf((double)x * x + (double)y * y);
}
}  // namespace _hypotf
using _hypotf::hypotf;

namespace _fma {
struct num {
  uint64_t m;
  int e;
  int sign;
};
inline struct num normalize(double x) restrict(cpu, amp) {
  uint64_t ix = asuint64(x);
  int e = ix >> 52;
  int sign = e & 0x800;
  e &= 0x7ff;
  if(! e) {
    ix = asuint64(x * 0x1p63);
    e = ix >> 52 & 0x7ff;
    e = e ? e - 63 : 0x800;
  }
  ix &= (uint64_t(1ULL) << 52) - 1;
  ix |= uint64_t(1ULL) << 52;
  ix <<= 1;
  e -= 0x3ff + 52 + 1;
  struct num r = {ix, e, sign};
  return r;
}
inline void mul(uint64_t* hi, uint64_t* lo, uint64_t x, uint64_t y) restrict(cpu, amp) {
  uint64_t t1, t2, t3;
  uint64_t xlo = (uint32_t)x, xhi = x >> 32;
  uint64_t ylo = (uint32_t)y, yhi = y >> 32;
  t1 = xlo * ylo;
  t2 = xlo * yhi + xhi * ylo;
  t3 = xhi * yhi;
  *lo = t1 + (t2 << 32);
  *hi = t3 + (t2 >> 32) + (t1 > *lo);
}
inline double fma(double x, double y, double z) restrict(cpu, amp) {
  struct num nx, ny, nz;
  nx = normalize(x);
  ny = normalize(y);
  nz = normalize(z);
  if(nx.e >= (0x7ff - 0x3ff - 52 - 1) || ny.e >= (0x7ff - 0x3ff - 52 - 1))
    return x * y + z;
  if(nz.e >= (0x7ff - 0x3ff - 52 - 1)) {
    if(nz.e > (0x7ff - 0x3ff - 52 - 1))
      return x * y;
    return z;
  }
  uint64_t rhi, rlo, zhi, zlo;
  mul(&rhi, &rlo, nx.m, ny.m);
  int e = nx.e + ny.e;
  int d = nz.e - e;
  if(d > 0) {
    if(d < 64) {
      zlo = nz.m << d;
      zhi = nz.m >> 64 - d;
    }
    else {
      zlo = 0;
      zhi = nz.m;
      e = nz.e - 64;
      d -= 64;
      if(d == 0) {}
      else if(d < 64) {
        rlo = rhi << 64 - d | rlo >> d | ! ! (rlo << 64 - d);
        rhi = rhi >> d;
      }
      else {
        rlo = 1;
        rhi = 0;
      }
    }
  }
  else {
    zhi = 0;
    d = -d;
    if(d == 0) {
      zlo = nz.m;
    }
    else if(d < 64) {
      zlo = nz.m >> d | ! ! (nz.m << 64 - d);
    }
    else {
      zlo = 1;
    }
  }
  int sign = nx.sign ^ ny.sign;
  int samesign = ! (sign ^ nz.sign);
  int nonzero = 1;
  if(samesign) {
    rlo += zlo;
    rhi += zhi + (rlo < zlo);
  }
  else {
    uint64_t t = rlo;
    rlo -= zlo;
    rhi = rhi - zhi - (t < rlo);
    if(rhi >> 63) {
      rlo = -rlo;
      rhi = -rhi - ! ! rlo;
      sign = ! sign;
    }
    nonzero = ! ! rhi;
  }
  if(nonzero) {
    e += 64;
    d = a_clz_64(rhi) - 1;
    rhi = rhi << d | rlo >> 64 - d | ! ! (rlo << d);
  }
  else if(rlo) {
    d = a_clz_64(rlo) - 1;
    if(d < 0)
      rhi = rlo >> 1 | (rlo & 1);
    else
      rhi = rlo << d;
  }
  else {
    return x * y + z;
  }
  e -= d;
  int64_t i = (int64_t)rhi;
  if(sign)
    i = -i;
  double r = i;
  if(e < -1022 - 62) {
    if(e == -1022 - 63) {
      double c = 0x1p63;
      if(sign)
        c = -c;
      if(r == c) {
        float fltmin = 0x0.ffffff8p-63 * 1.17549435082228750797e-38F * r;
        return 2.22507385850720138309e-308 / 1.17549435082228750797e-38F * fltmin;
      }
      if(rhi << 53) {
        i = (int64_t)(rhi >> 1 | (rhi & 1) | uint64_t(1ULL) << 62);
        if(sign)
          i = -i;
        r = i;
        r = 2 * r - c;
        {
          double_t tiny = 2.22507385850720138309e-308 / 1.17549435082228750797e-38F * r;
          r += (double)(tiny * tiny) * (r - r);
        }
      }
    }
    else {
      d = 10;
      i = (int64_t)((rhi >> d | ! ! (rhi << 64 - d)) << d);
      if(sign)
        i = -i;
      r = i;
    }
  }
  return scalbn(r, e);
}
}  // namespace _fma
using _fma::fma;

namespace _fmaf {
inline float fmaf(float x, float y, float z) restrict(cpu, amp) {
  double xy = (double)x * y;
  uint64_t u = asuint64(xy + z);
  int e = u >> 52 & 0x7ff;
  int halfway = (u & 0x1fffffff) == 0x10000000;
  int tiny = e <= 0x3ff - 126 && e >= 0x3ff - 149;
  if(! halfway && ! tiny)
    return (float)asdouble(u);
  if(e != 0x7ff) {
    int s = u >> 63;
    double t = s == (xy < z) ? xy - asdouble(u) + z : z - asdouble(u) + xy;
    if(t) {
      u -= s ^ (t < 0);
      u |= 1;
    }
  }
  return (float)asdouble(u);
}
}  // namespace _fmaf
using _fmaf::fmaf;

namespace _exp {
/*
 * Double-precision e^x function.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline double specialcase(double_t tmp, uint64_t sbits, uint64_t ki) restrict(cpu, amp) {
  double_t scale, y;
  if((ki & 0x80000000) == 0) {
    sbits -= uint64_t(1009ULL) << 52;
    scale = asdouble(sbits);
    y = 0x1p1009 * (scale + scale * tmp);
    return eval_as_double(y);
  }
  sbits += uint64_t(1022ULL) << 52;
  scale = asdouble(sbits);
  y = scale + scale * tmp;
  if(y < 1.0) {
    double_t hi, lo;
    lo = scale - y + scale * tmp;
    hi = 1.0 + y;
    lo = 1.0 - hi + y + lo;
    y = eval_as_double(hi + lo) - 1.0;
    if(1 && y == 0.0)
      y = 0.0;
    fp_force_eval(fp_barrier(0x1p-1022) * 0x1p-1022);
  }
  y = 0x1p-1022 * y;
  return eval_as_double(y);
}
inline uint32_t top12(double x) restrict(cpu, amp) {
  return asuint64(x) >> 52;
}
inline double exp(double x) restrict(cpu, amp) {
  uint32_t abstop;
  uint64_t ki, idx, top, sbits;
  double_t kd, z, r, r2, scale, tail, tmp;
  abstop = top12(x) & 0x7ff;
  if((abstop - top12(0x1p-54) >= top12(512.0) - top12(0x1p-54))) {
    if(abstop - top12(0x1p-54) >= 0x80000000)
      return 1 ? 1.0 + x : 1.0;
    if(abstop >= top12(1024.0)) {
      if(asuint64(x) == asuint64(-__builtin_inff()))
        return 0.0;
      if(abstop >= top12(__builtin_inff()))
        return 1.0 + x;
      if(asuint64(x) >> 63)
        return __math_uflow(0);
      else
        return __math_oflow(0);
    }
    abstop = 0;
  }
  z = __exp_data.invln2N * x;
  kd = eval_as_double(z + __exp_data.shift);
  ki = asuint64(kd);
  kd -= __exp_data.shift;
  r = x + kd * __exp_data.negln2hiN + kd * __exp_data.negln2loN;
  idx = 2 * (ki % (1 << 7));
  top = ki << (52 - 7);
  tail = asdouble(__exp_data.tab[(uint32_t)(idx)]);
  sbits = __exp_data.tab[(uint32_t)(idx + 1)] + top;
  r2 = r * r;
  tmp = tail + r + r2 * (__exp_data.poly[(uint32_t)(5 - 5)] + r * __exp_data.poly[(uint32_t)(6 - 5)]) +
        r2 * r2 * (__exp_data.poly[(uint32_t)(7 - 5)] + r * __exp_data.poly[(uint32_t)(8 - 5)]);
  if((abstop == 0))
    return specialcase(tmp, sbits, ki);
  scale = asdouble(sbits);
  return eval_as_double(scale + scale * tmp);
}
}  // namespace _exp
using _exp::exp;

namespace _exp2 {
/*
 * Double-precision 2^x function.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline double specialcase(double_t tmp, uint64_t sbits, uint64_t ki) restrict(cpu, amp) {
  double_t scale, y;
  if((ki & 0x80000000) == 0) {
    sbits -= uint64_t(1ULL) << 52;
    scale = asdouble(sbits);
    y = 2 * (scale + scale * tmp);
    return eval_as_double(y);
  }
  sbits += uint64_t(1022ULL) << 52;
  scale = asdouble(sbits);
  y = scale + scale * tmp;
  if(y < 1.0) {
    double_t hi, lo;
    lo = scale - y + scale * tmp;
    hi = 1.0 + y;
    lo = 1.0 - hi + y + lo;
    y = eval_as_double(hi + lo) - 1.0;
    if(1 && y == 0.0)
      y = 0.0;
    fp_force_eval(fp_barrier(0x1p-1022) * 0x1p-1022);
  }
  y = 0x1p-1022 * y;
  return eval_as_double(y);
}
inline uint32_t top12(double x) restrict(cpu, amp) {
  return asuint64(x) >> 52;
}
inline double exp2(double x) restrict(cpu, amp) {
  uint32_t abstop;
  uint64_t ki, idx, top, sbits;
  double_t kd, r, r2, scale, tail, tmp;
  abstop = top12(x) & 0x7ff;
  if((abstop - top12(0x1p-54) >= top12(512.0) - top12(0x1p-54))) {
    if(abstop - top12(0x1p-54) >= 0x80000000)
      return 1 ? 1.0 + x : 1.0;
    if(abstop >= top12(1024.0)) {
      if(asuint64(x) == asuint64(-__builtin_inff()))
        return 0.0;
      if(abstop >= top12(__builtin_inff()))
        return 1.0 + x;
      if(! (asuint64(x) >> 63))
        return __math_oflow(0);
      else if(asuint64(x) >= asuint64(-1075.0))
        return __math_uflow(0);
    }
    if(2 * asuint64(x) > 2 * asuint64(928.0))
      abstop = 0;
  }
  kd = eval_as_double(x + __exp_data.exp2_shift);
  ki = asuint64(kd);
  kd -= __exp_data.exp2_shift;
  r = x - kd;
  idx = 2 * (ki % (1 << 7));
  top = ki << (52 - 7);
  tail = asdouble(__exp_data.tab[(uint32_t)(idx)]);
  sbits = __exp_data.tab[(uint32_t)(idx + 1)] + top;
  r2 = r * r;
  tmp = tail + r * __exp_data.exp2_poly[(uint32_t)(0)] + r2 * (__exp_data.exp2_poly[(uint32_t)(1)] + r * __exp_data.exp2_poly[(uint32_t)(2)]) +
        r2 * r2 * (__exp_data.exp2_poly[(uint32_t)(3)] + r * __exp_data.exp2_poly[(uint32_t)(4)]);
  if((abstop == 0))
    return specialcase(tmp, sbits, ki);
  scale = asdouble(sbits);
  return eval_as_double(scale + scale * tmp);
}
}  // namespace _exp2
using _exp2::exp2;

namespace _expf {
/*
 * Single-precision e^x function.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline uint32_t top12(float x) restrict(cpu, amp) {
  return asuint(x) >> 20;
}
inline float expf(float x) restrict(cpu, amp) {
  uint32_t abstop;
  uint64_t ki, t;
  double_t kd, xd, z, r, r2, y, s;
  xd = (double_t)x;
  abstop = top12(x) & 0x7ff;
  if((abstop >= top12(88.0f))) {
    if(asuint(x) == asuint(-__builtin_inff()))
      return 0.0f;
    if(abstop >= top12(__builtin_inff()))
      return x + x;
    if(x > 0x1.62e42ep6f)
      return __math_oflowf(0);
    if(x < -0x1.9fe368p6f)
      return __math_uflowf(0);
  }
  z = __exp2f_data.invln2_scaled * xd;
  kd = eval_as_double(z + __exp2f_data.shift);
  ki = asuint64(kd);
  kd -= __exp2f_data.shift;
  r = z - kd;
  t = __exp2f_data.tab[(uint32_t)(ki % (1 << 5))];
  t += ki << (52 - 5);
  s = asdouble(t);
  z = __exp2f_data.poly_scaled[(uint32_t)(0)] * r + __exp2f_data.poly_scaled[(uint32_t)(1)];
  r2 = r * r;
  y = __exp2f_data.poly_scaled[(uint32_t)(2)] * r + 1;
  y = z * r2 + y;
  y = y * s;
  return eval_as_float(y);
}
}  // namespace _expf
using _expf::expf;

namespace _exp2f {
/*
 * Single-precision 2^x function.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline uint32_t top12(float x) restrict(cpu, amp) {
  return asuint(x) >> 20;
}
inline float exp2f(float x) restrict(cpu, amp) {
  uint32_t abstop;
  uint64_t ki, t;
  double_t kd, xd, z, r, r2, y, s;
  xd = (double_t)x;
  abstop = top12(x) & 0x7ff;
  if((abstop >= top12(128.0f))) {
    if(asuint(x) == asuint(-__builtin_inff()))
      return 0.0f;
    if(abstop >= top12(__builtin_inff()))
      return x + x;
    if(x > 0.0f)
      return __math_oflowf(0);
    if(x <= -150.0f)
      return __math_uflowf(0);
  }
  kd = eval_as_double(xd + __exp2f_data.shift_scaled);
  ki = asuint64(kd);
  kd -= __exp2f_data.shift_scaled;
  r = xd - kd;
  t = __exp2f_data.tab[(uint32_t)(ki % (1 << 5))];
  t += ki << (52 - 5);
  s = asdouble(t);
  z = __exp2f_data.poly[(uint32_t)(0)] * r + __exp2f_data.poly[(uint32_t)(1)];
  r2 = r * r;
  y = __exp2f_data.poly[(uint32_t)(2)] * r + 1;
  y = z * r2 + y;
  y = y * s;
  return eval_as_float(y);
}
}  // namespace _exp2f
using _exp2f::exp2f;

namespace _expm1 {
/* origin: FreeBSD /usr/src/lib/msun/src/s_expm1.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double o_threshold = 7.09782712893383973096e+02, ln2_hi = 6.93147180369123816490e-01, ln2_lo = 1.90821492927058770002e-10,
                        invln2 = 1.44269504088896338700e+00, __q1 = -3.33333333333331316428e-02, __q2 = 1.58730158725481460165e-03,
                        __q3 = -7.93650757867487942473e-05, __q4 = 4.00821782732936239552e-06, __q5 = -2.01099218183624371326e-07;
inline double expm1(double x) restrict(cpu, amp) {
  double_t y, hi, lo, c, t, e, hxs, hfx, r1, twopk;
  uint64_t u = asuint64(x);
  uint32_t hx = u >> 32 & 0x7fffffff;
  int k, sign = u >> 63;
  if(hx >= 0x4043687A) {
    if(__isnan(x))
      return x;
    if(sign)
      return -1;
    if(x > o_threshold) {
      x *= 0x1p1023;
      return x;
    }
  }
  if(hx > 0x3fd62e42) {
    if(hx < 0x3FF0A2B2) {
      if(! sign) {
        hi = x - ln2_hi;
        lo = ln2_lo;
        k = 1;
      }
      else {
        hi = x + ln2_hi;
        lo = -ln2_lo;
        k = -1;
      }
    }
    else {
      k = invln2 * x + (sign ? -0.5 : 0.5);
      t = k;
      hi = x - t * ln2_hi;
      lo = t * ln2_lo;
    }
    x = hi - lo;
    c = (hi - x) - lo;
  }
  else if(hx < 0x3c900000) {
    if(hx < 0x00100000)
      ((void)((float)x));
    return x;
  }
  else
    k = 0;
  hfx = 0.5 * x;
  hxs = x * hfx;
  r1 = 1.0 + hxs * (__q1 + hxs * (__q2 + hxs * (__q3 + hxs * (__q4 + hxs * __q5))));
  t = 3.0 - r1 * hfx;
  e = hxs * ((r1 - t) / (6.0 - x * t));
  if(k == 0)
    return x - (x * e - hxs);
  e = x * (e - c) - c;
  e -= hxs;
  if(k == -1)
    return 0.5 * (x - e) - 0.5;
  if(k == 1) {
    if(x < -0.25)
      return -2.0 * (e - (x + 0.5));
    return 1.0 + 2.0 * (x - e);
  }
  u = (uint64_t)(0x3ff + k) << 52;
  twopk = asdouble(u);
  if(k < 0 || k > 56) {
    y = x - e + 1.0;
    if(k == 1024)
      y = y * 2.0 * 0x1p1023;
    else
      y = y * twopk;
    return y - 1.0;
  }
  u = (uint64_t)(0x3ff - k) << 52;
  if(k < 20)
    y = (x - e + (1 - asdouble(u))) * twopk;
  else
    y = (x - (e + asdouble(u)) + 1) * twopk;
  return y;
}
}  // namespace _expm1
using _expm1::expm1;

namespace _expm1f {
/* origin: FreeBSD /usr/src/lib/msun/src/s_expm1f.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float ln2_hi = 6.9313812256e-01, ln2_lo = 9.0580006145e-06, invln2 = 1.4426950216e+00, __q1 = -3.3333212137e-2, __q2 = 1.5807170421e-3;
inline float expm1f(float x) restrict(cpu, amp) {
  float_t y, hi, lo, c, t, e, hxs, hfx, r1, twopk;
  uint32_t u = asuint(x);
  uint32_t hx = u & 0x7fffffff;
  int k, sign = u >> 31;
  if(hx >= 0x4195b844) {
    if(hx > 0x7f800000)
      return x;
    if(sign)
      return -1;
    if(hx > 0x42b17217) {
      x *= 0x1p127f;
      return x;
    }
  }
  if(hx > 0x3eb17218) {
    if(hx < 0x3F851592) {
      if(! sign) {
        hi = x - ln2_hi;
        lo = ln2_lo;
        k = 1;
      }
      else {
        hi = x + ln2_hi;
        lo = -ln2_lo;
        k = -1;
      }
    }
    else {
      k = invln2 * x + (sign ? -0.5f : 0.5f);
      t = k;
      hi = x - t * ln2_hi;
      lo = t * ln2_lo;
    }
    x = hi - lo;
    c = (hi - x) - lo;
  }
  else if(hx < 0x33000000) {
    if(hx < 0x00800000)
      ((void)(x * x));
    return x;
  }
  else
    k = 0;
  hfx = 0.5f * x;
  hxs = x * hfx;
  r1 = 1.0f + hxs * (__q1 + hxs * __q2);
  t = 3.0f - r1 * hfx;
  e = hxs * ((r1 - t) / (6.0f - x * t));
  if(k == 0)
    return x - (x * e - hxs);
  e = x * (e - c) - c;
  e -= hxs;
  if(k == -1)
    return 0.5f * (x - e) - 0.5f;
  if(k == 1) {
    if(x < -0.25f)
      return -2.0f * (e - (x + 0.5f));
    return 1.0f + 2.0f * (x - e);
  }
  u = (0x7f + k) << 23;
  twopk = asfloat(u);
  if(k < 0 || k > 56) {
    y = x - e + 1.0f;
    if(k == 128)
      y = y * 2.0f * 0x1p127f;
    else
      y = y * twopk;
    return y - 1.0f;
  }
  u = (0x7f - k) << 23;
  if(k < 23)
    y = (x - e + (1 - asfloat(u))) * twopk;
  else
    y = (x - (e + asfloat(u)) + 1) * twopk;
  return y;
}
}  // namespace _expm1f
using _expm1f::expm1f;

namespace _expo2 {
inline constexpr int k = 2043;
inline constexpr double kln2 = 0x1.62066151add8bp+10;
inline double __expo2(double x, double sign) restrict(cpu, amp) {
  double scale;
  do {
    (scale) = __dmake((0), ((uint32_t)(0x3ff + k / 2) << 20));
  } while(0);
  return exp(x - kln2) * (sign * scale) * scale;
}
}  // namespace _expo2
using _expo2::__expo2;

namespace _expo2f {
inline constexpr int k = 235;
inline constexpr float kln2 = 0x1.45c778p+7f;
inline float __expo2f(float x, float sign) restrict(cpu, amp) {
  float scale;
  do {
    (scale) = asfloat((uint32_t)(0x7f + k / 2) << 23);
  } while(0);
  return expf(x - kln2) * (sign * scale) * scale;
}
}  // namespace _expo2f
using _expo2f::__expo2f;

namespace _log {
/*
 * Double-precision log(x) function.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline uint32_t top16(double x) restrict(cpu, amp) {
  return asuint64(x) >> 48;
}
inline double log(double x) restrict(cpu, amp) {
  double_t w, z, r, r2, r3, y, invc, logc, kd, hi, lo;
  uint64_t ix, iz, tmp;
  uint32_t top;
  int k, i;
  ix = asuint64(x);
  top = top16(x);
  if((ix - asuint64(1.0 - 0x1p-4) < asuint64(1.0 + 0x1.09p-4) - asuint64(1.0 - 0x1p-4))) {
    if(1 && (ix == asuint64(1.0)))
      return 0;
    r = x - 1.0;
    r2 = r * r;
    r3 = r * r2;
    y = r3 * (__log_data.poly1[(uint32_t)(1)] + r * __log_data.poly1[(uint32_t)(2)] + r2 * __log_data.poly1[(uint32_t)(3)] +
              r3 * (__log_data.poly1[(uint32_t)(4)] + r * __log_data.poly1[(uint32_t)(5)] + r2 * __log_data.poly1[(uint32_t)(6)] +
                    r3 * (__log_data.poly1[(uint32_t)(7)] + r * __log_data.poly1[(uint32_t)(8)] + r2 * __log_data.poly1[(uint32_t)(9)] +
                          r3 * __log_data.poly1[(uint32_t)(10)])));
    w = r * 0x1p27;
    double_t rhi = r + w - w;
    double_t rlo = r - rhi;
    w = rhi * rhi * __log_data.poly1[(uint32_t)(0)];
    hi = r + w;
    lo = r - hi + w;
    lo += __log_data.poly1[(uint32_t)(0)] * rlo * (rhi + r);
    y += lo;
    y += hi;
    return eval_as_double(y);
  }
  if((top - 0x0010 >= 0x7ff0 - 0x0010)) {
    if(ix * 2 == 0)
      return __math_divzero(1);
    if(ix == asuint64(__builtin_inff()))
      return x;
    if((top & 0x8000) || (top & 0x7ff0) == 0x7ff0)
      return __math_invalid(x);
    ix = asuint64(x * 0x1p52);
    ix -= uint64_t(52ULL) << 52;
  }
  tmp = ix - uint64_t(0x3fe6000000000000ULL);
  i = (tmp >> (52 - 7)) % (1 << 7);
  k = (int64_t)tmp >> 52;
  iz = ix - (tmp & uint64_t(0xfffULL) << 52);
  invc = __log_data.tab[(uint32_t)(i)].invc;
  logc = __log_data.tab[(uint32_t)(i)].logc;
  z = asdouble(iz);
  r = (z - __log_data.tab2[(uint32_t)(i)].chi - __log_data.tab2[(uint32_t)(i)].clo) * invc;
  kd = (double_t)k;
  w = kd * __log_data.ln2hi + logc;
  hi = w + r;
  lo = w - hi + r + kd * __log_data.ln2lo;
  r2 = r * r;
  y = lo + r2 * __log_data.poly[(uint32_t)(0)] +
      r * r2 * (__log_data.poly[(uint32_t)(1)] + r * __log_data.poly[(uint32_t)(2)] + r2 * (__log_data.poly[(uint32_t)(3)] + r * __log_data.poly[(uint32_t)(4)])) + hi;
  return eval_as_double(y);
}
}  // namespace _log
using _log::log;

namespace _log2 {
/*
 * Double-precision log2(x) function.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline uint32_t top16(double x) restrict(cpu, amp) {
  return asuint64(x) >> 48;
}
inline double log2(double x) restrict(cpu, amp) {
  double_t z, r, r2, r4, y, invc, logc, kd, hi, lo, t1, t2, t3, p;
  uint64_t ix, iz, tmp;
  uint32_t top;
  int k, i;
  ix = asuint64(x);
  top = top16(x);
  if((ix - asuint64(1.0 - 0x1.5b51p-5) < asuint64(1.0 + 0x1.6ab2p-5) - asuint64(1.0 - 0x1.5b51p-5))) {
    if(1 && (ix == asuint64(1.0)))
      return 0;
    r = x - 1.0;
    double_t rhi, rlo;
    rhi = asdouble(asuint64(r) & -uint64_t(1ULL) << 32);
    rlo = r - rhi;
    hi = rhi * __log2_data.invln2hi;
    lo = rlo * __log2_data.invln2hi + r * __log2_data.invln2lo;
    r2 = r * r;
    r4 = r2 * r2;
    p = r2 * (__log2_data.poly1[(uint32_t)(0)] + r * __log2_data.poly1[(uint32_t)(1)]);
    y = hi + p;
    lo += hi - y + p;
    lo += r4 *
          (__log2_data.poly1[(uint32_t)(2)] + r * __log2_data.poly1[(uint32_t)(3)] + r2 * (__log2_data.poly1[(uint32_t)(4)] + r * __log2_data.poly1[(uint32_t)(5)]) +
           r4 * (__log2_data.poly1[(uint32_t)(6)] + r * __log2_data.poly1[(uint32_t)(7)] +
                 r2 * (__log2_data.poly1[(uint32_t)(8)] + r * __log2_data.poly1[(uint32_t)(9)])));
    y += lo;
    return eval_as_double(y);
  }
  if((top - 0x0010 >= 0x7ff0 - 0x0010)) {
    if(ix * 2 == 0)
      return __math_divzero(1);
    if(ix == asuint64(__builtin_inff()))
      return x;
    if((top & 0x8000) || (top & 0x7ff0) == 0x7ff0)
      return __math_invalid(x);
    ix = asuint64(x * 0x1p52);
    ix -= uint64_t(52ULL) << 52;
  }
  tmp = ix - uint64_t(0x3fe6000000000000ULL);
  i = (tmp >> (52 - 6)) % (1 << 6);
  k = (int64_t)tmp >> 52;
  iz = ix - (tmp & uint64_t(0xfffULL) << 52);
  invc = __log2_data.tab[(uint32_t)(i)].invc;
  logc = __log2_data.tab[(uint32_t)(i)].logc;
  z = asdouble(iz);
  kd = (double_t)k;
  double_t rhi, rlo;
  r = (z - __log2_data.tab2[(uint32_t)(i)].chi - __log2_data.tab2[(uint32_t)(i)].clo) * invc;
  rhi = asdouble(asuint64(r) & -uint64_t(1ULL) << 32);
  rlo = r - rhi;
  t1 = rhi * __log2_data.invln2hi;
  t2 = rlo * __log2_data.invln2hi + r * __log2_data.invln2lo;
  t3 = kd + logc;
  hi = t3 + t1;
  lo = t3 - hi + t1 + t2;
  r2 = r * r;
  r4 = r2 * r2;
  p = __log2_data.poly[(uint32_t)(0)] + r * __log2_data.poly[(uint32_t)(1)] + r2 * (__log2_data.poly[(uint32_t)(2)] + r * __log2_data.poly[(uint32_t)(3)]) +
      r4 * (__log2_data.poly[(uint32_t)(4)] + r * __log2_data.poly[(uint32_t)(5)]);
  y = lo + r2 * p + hi;
  return eval_as_double(y);
}
}  // namespace _log2
using _log2::log2;

namespace _logf {
/*
 * Single-precision log function.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline float logf(float x) restrict(cpu, amp) {
  double_t z, r, r2, y, y0, invc, logc;
  uint32_t ix, iz, tmp;
  int k, i;
  ix = asuint(x);
  if(1 && (ix == 0x3f800000))
    return 0;
  if((ix - 0x00800000 >= 0x7f800000 - 0x00800000)) {
    if(ix * 2 == 0)
      return __math_divzerof(1);
    if(ix == 0x7f800000)
      return x;
    if((ix & 0x80000000) || ix * 2 >= 0xff000000)
      return __math_invalidf(x);
    ix = asuint(x * 0x1p23f);
    ix -= 23 << 23;
  }
  tmp = ix - 0x3f330000;
  i = (tmp >> (23 - 4)) % (1 << 4);
  k = (int32_t)tmp >> 23;
  iz = ix - (tmp & 0xff800000);
  invc = __logf_data.tab[(uint32_t)(i)].invc;
  logc = __logf_data.tab[(uint32_t)(i)].logc;
  z = (double_t)asfloat(iz);
  r = z * invc - 1;
  y0 = logc + (double_t)k * __logf_data.ln2;
  r2 = r * r;
  y = __logf_data.poly[(uint32_t)(1)] * r + __logf_data.poly[(uint32_t)(2)];
  y = __logf_data.poly[(uint32_t)(0)] * r2 + y;
  y = y * r2 + (y0 + r);
  return eval_as_float(y);
}
}  // namespace _logf
using _logf::logf;

namespace _log2f {
/*
 * Single-precision log2 function.
 *
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline float log2f(float x) restrict(cpu, amp) {
  double_t z, r, r2, p, y, y0, invc, logc;
  uint32_t ix, iz, top, tmp;
  int k, i;
  ix = asuint(x);
  if(1 && (ix == 0x3f800000))
    return 0;
  if((ix - 0x00800000 >= 0x7f800000 - 0x00800000)) {
    if(ix * 2 == 0)
      return __math_divzerof(1);
    if(ix == 0x7f800000)
      return x;
    if((ix & 0x80000000) || ix * 2 >= 0xff000000)
      return __math_invalidf(x);
    ix = asuint(x * 0x1p23f);
    ix -= 23 << 23;
  }
  tmp = ix - 0x3f330000;
  i = (tmp >> (23 - 4)) % (1 << 4);
  top = tmp & 0xff800000;
  iz = ix - top;
  k = (int32_t)tmp >> 23;
  invc = __log2f_data.tab[(uint32_t)(i)].invc;
  logc = __log2f_data.tab[(uint32_t)(i)].logc;
  z = (double_t)asfloat(iz);
  r = z * invc - 1;
  y0 = logc + (double_t)k;
  r2 = r * r;
  y = __log2f_data.poly[(uint32_t)(1)] * r + __log2f_data.poly[(uint32_t)(2)];
  y = __log2f_data.poly[(uint32_t)(0)] * r2 + y;
  p = __log2f_data.poly[(uint32_t)(3)] * r + y0;
  y = y * r2 + p;
  return eval_as_float(y);
}
}  // namespace _log2f
using _log2f::log2f;

namespace _log10 {
/* origin: FreeBSD /usr/src/lib/msun/src/e_log10.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double ivln10hi = 4.34294481878168880939e-01, ivln10lo = 2.50829467116452752298e-11, log10_2hi = 3.01029995663611771306e-01,
                        log10_2lo = 3.69423907715893078616e-13, Lg1 = 6.666666666666735130e-01, Lg2 = 3.999999999940941908e-01, Lg3 = 2.857142874366239149e-01,
                        Lg4 = 2.222219843214978396e-01, Lg5 = 1.818357216161805012e-01, Lg6 = 1.531383769920937332e-01, Lg7 = 1.479819860511658591e-01;
inline double log10(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double_t hfsq, f, s, z, __r, w, t1, t2, dk, y, hi, lo, val_hi, val_lo;
  uint32_t hx;
  int k;
  hx = u >> 32;
  k = 0;
  if(hx < 0x00100000 || hx >> 31) {
    if(u << 1 == 0)
      return -1 / (x * x);
    if(hx >> 31)
      return __builtin_nanf("");
    k -= 54;
    x *= 0x1p54;
    u = asuint64(x);
    hx = u >> 32;
  }
  else if(hx >= 0x7ff00000) {
    return x;
  }
  else if(hx == 0x3ff00000 && u << 32 == 0)
    return 0;
  hx += 0x3ff00000 - 0x3fe6a09e;
  k += (int)(hx >> 20) - 0x3ff;
  hx = (hx & 0x000fffff) + 0x3fe6a09e;
  u = (uint64_t)hx << 32 | (u & 0xffffffff);
  x = asdouble(u);
  f = x - 1.0;
  hfsq = 0.5 * f * f;
  s = f / (2.0 + f);
  z = s * s;
  w = z * z;
  t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
  t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
  __r = t2 + t1;
  hi = f - hfsq;
  u = asuint64(hi);
  u &= (uint64_t)-1 << 32;
  hi = asdouble(u);
  lo = f - hi - hfsq + s * (hfsq + __r);
  val_hi = hi * ivln10hi;
  dk = k;
  y = dk * log10_2hi;
  val_lo = dk * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi;
  w = y + val_hi;
  val_lo += (y - w) + val_hi;
  val_hi = w;
  return val_lo + val_hi;
}
}  // namespace _log10
using _log10::log10;

namespace _log10f {
/* origin: FreeBSD /usr/src/lib/msun/src/e_log10f.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float ivln10hi = 4.3432617188e-01, ivln10lo = -3.1689971365e-05, log10_2hi = 3.0102920532e-01, log10_2lo = 7.9034151668e-07, Lg1 = 0xaaaaaa.0p-24,
                       Lg2 = 0xccce13.0p-25, Lg3 = 0x91e9ee.0p-25, Lg4 = 0xf89e26.0p-26;
inline float log10f(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  float_t hfsq, f, s, z, __r, w, t1, t2, dk, hi, lo;
  uint32_t ix;
  int k;
  ix = u;
  k = 0;
  if(ix < 0x00800000 || ix >> 31) {
    if(ix << 1 == 0)
      return -1 / (x * x);
    if(ix >> 31)
      return __builtin_nanf("");
    k -= 25;
    x *= 0x1p25f;
    u = asuint(x);
    ix = u;
  }
  else if(ix >= 0x7f800000) {
    return x;
  }
  else if(ix == 0x3f800000)
    return 0;
  ix += 0x3f800000 - 0x3f3504f3;
  k += (int)(ix >> 23) - 0x7f;
  ix = (ix & 0x007fffff) + 0x3f3504f3;
  u = ix;
  x = asfloat(u);
  f = x - 1.0f;
  s = f / (2.0f + f);
  z = s * s;
  w = z * z;
  t1 = w * (Lg2 + w * Lg4);
  t2 = z * (Lg1 + w * Lg3);
  __r = t2 + t1;
  hfsq = 0.5f * f * f;
  hi = f - hfsq;
  u = asuint(hi);
  u &= 0xfffff000;
  hi = asfloat(u);
  lo = f - hi - hfsq + s * (hfsq + __r);
  dk = k;
  return dk * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi + hi * ivln10hi + dk * log10_2hi;
}
}  // namespace _log10f
using _log10f::log10f;

namespace _log1p {
/* origin: FreeBSD /usr/src/lib/msun/src/s_log1p.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double ln2_hi = 6.93147180369123816490e-01, ln2_lo = 1.90821492927058770002e-10, Lg1 = 6.666666666666735130e-01, Lg2 = 3.999999999940941908e-01,
                        Lg3 = 2.857142874366239149e-01, Lg4 = 2.222219843214978396e-01, Lg5 = 1.818357216161805012e-01, Lg6 = 1.531383769920937332e-01,
                        Lg7 = 1.479819860511658591e-01;
inline double log1p(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double_t hfsq, f, c, s, z, __r, w, t1, t2, dk;
  uint32_t hx, hu;
  int k;
  hx = u >> 32;
  k = 1;
  if(hx < 0x3fda827a || hx >> 31) {
    if(hx >= 0xbff00000) {
      if(x == -1)
        return -__builtin_inff();
      return __builtin_nanf("");
    }
    if(hx << 1 < 0x3ca00000 << 1) {
      if((hx & 0x7ff00000) == 0)
        ((void)((float)x));
      return x;
    }
    if(hx <= 0xbfd2bec4) {
      k = 0;
      c = 0;
      f = x;
    }
  }
  else if(hx >= 0x7ff00000)
    return x;
  if(k) {
    u = asuint64(1 + x);
    hu = u >> 32;
    hu += 0x3ff00000 - 0x3fe6a09e;
    k = (int)(hu >> 20) - 0x3ff;
    if(k < 54) {
      c = k >= 2 ? 1 - (asdouble(u) - x) : x - (asdouble(u) - 1);
      c /= asdouble(u);
    }
    else
      c = 0;
    hu = (hu & 0x000fffff) + 0x3fe6a09e;
    u = (uint64_t)hu << 32 | (u & 0xffffffff);
    f = asdouble(u) - 1;
  }
  hfsq = 0.5 * f * f;
  s = f / (2.0 + f);
  z = s * s;
  w = z * z;
  t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
  t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
  __r = t2 + t1;
  dk = k;
  return s * (hfsq + __r) + (dk * ln2_lo + c) - hfsq + f + dk * ln2_hi;
}
}  // namespace _log1p
using _log1p::log1p;

namespace _log1pf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_log1pf.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float ln2_hi = 6.9313812256e-01, ln2_lo = 9.0580006145e-06, Lg1 = 0xaaaaaa.0p-24, Lg2 = 0xccce13.0p-25, Lg3 = 0x91e9ee.0p-25, Lg4 = 0xf89e26.0p-26;
inline float log1pf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  float_t hfsq, f, c, s, z, __r, w, t1, t2, dk;
  uint32_t ix, iu;
  int k;
  ix = u;
  k = 1;
  if(ix < 0x3ed413d0 || ix >> 31) {
    if(ix >= 0xbf800000) {
      if(x == -1)
        return -__builtin_inff();
      return __builtin_nanf("");
    }
    if(ix << 1 < 0x33800000 << 1) {
      if((ix & 0x7f800000) == 0)
        ((void)(x * x));
      return x;
    }
    if(ix <= 0xbe95f619) {
      k = 0;
      c = 0;
      f = x;
    }
  }
  else if(ix >= 0x7f800000)
    return x;
  if(k) {
    u = asuint(1 + x);
    iu = u;
    iu += 0x3f800000 - 0x3f3504f3;
    k = (int)(iu >> 23) - 0x7f;
    if(k < 25) {
      c = k >= 2 ? 1 - (asfloat(u) - x) : x - (asfloat(u) - 1);
      c /= asfloat(u);
    }
    else
      c = 0;
    iu = (iu & 0x007fffff) + 0x3f3504f3;
    u = iu;
    f = asfloat(u) - 1;
  }
  s = f / (2.0f + f);
  z = s * s;
  w = z * z;
  t1 = w * (Lg2 + w * Lg4);
  t2 = z * (Lg1 + w * Lg3);
  __r = t2 + t1;
  hfsq = 0.5f * f * f;
  dk = k;
  return s * (hfsq + __r) + (dk * ln2_lo + c) - hfsq + f + dk * ln2_hi;
}
}  // namespace _log1pf
using _log1pf::log1pf;

namespace _pow {
/*
 * Double-precision x^y function.
 *
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

/*
 * Copyright (c) 2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline uint32_t top12(double x) restrict(cpu, amp) {
  return asuint64(x) >> 52;
}
inline double_t log_inline(uint64_t ix, double_t* tail) restrict(cpu, amp) {
  double_t z, r, y, invc, logc, logctail, kd, hi, t1, t2, lo, lo1, lo2, p;
  uint64_t iz, tmp;
  int k, i;
  tmp = ix - uint64_t(0x3fe6955500000000ULL);
  i = (tmp >> (52 - 7)) % (1 << 7);
  k = (int64_t)tmp >> 52;
  iz = ix - (tmp & uint64_t(0xfffULL) << 52);
  z = asdouble(iz);
  kd = (double_t)k;
  invc = __pow_log_data.tab[(uint32_t)(i)].invc;
  logc = __pow_log_data.tab[(uint32_t)(i)].logc;
  logctail = __pow_log_data.tab[(uint32_t)(i)].logctail;
  double_t zhi = asdouble((iz + (uint64_t(1ULL) << 31)) & (-uint64_t(1ULL) << 32));
  double_t zlo = z - zhi;
  double_t rhi = zhi * invc - 1.0;
  double_t rlo = zlo * invc;
  r = rhi + rlo;
  t1 = kd * __pow_log_data.ln2hi + logc;
  t2 = t1 + r;
  lo1 = kd * __pow_log_data.ln2lo + logctail;
  lo2 = t1 - t2 + r;
  double_t ar, ar2, ar3, lo3, lo4;
  ar = __pow_log_data.poly[(uint32_t)(0)] * r;
  ar2 = r * ar;
  ar3 = r * ar2;
  double_t arhi = __pow_log_data.poly[(uint32_t)(0)] * rhi;
  double_t arhi2 = rhi * arhi;
  hi = t2 + arhi2;
  lo3 = rlo * (ar + arhi);
  lo4 = t2 - hi + arhi2;
  p =
      (ar3 * (__pow_log_data.poly[(uint32_t)(1)] + r * __pow_log_data.poly[(uint32_t)(2)] +
              ar2 * (__pow_log_data.poly[(uint32_t)(3)] + r * __pow_log_data.poly[(uint32_t)(4)] +
                     ar2 * (__pow_log_data.poly[(uint32_t)(5)] + r * __pow_log_data.poly[(uint32_t)(6)]))));
  lo = lo1 + lo2 + lo3 + lo4 + p;
  y = hi + lo;
  *tail = hi - y + lo;
  return y;
}
inline double specialcase(double_t tmp, uint64_t sbits, uint64_t ki) restrict(cpu, amp) {
  double_t scale, y;
  if((ki & 0x80000000) == 0) {
    sbits -= uint64_t(1009ULL) << 52;
    scale = asdouble(sbits);
    y = 0x1p1009 * (scale + scale * tmp);
    return eval_as_double(y);
  }
  sbits += uint64_t(1022ULL) << 52;
  scale = asdouble(sbits);
  y = scale + scale * tmp;
  if(fabs(y) < 1.0) {
    double_t hi, lo, one = 1.0;
    if(y < 0.0)
      one = -1.0;
    lo = scale - y + scale * tmp;
    hi = one + y;
    lo = one - hi + y + lo;
    y = eval_as_double(hi + lo) - one;
    if(y == 0.0)
      y = asdouble(sbits & uint64_t(0x8000000000000000ULL));
    fp_force_eval(fp_barrier(0x1p-1022) * 0x1p-1022);
  }
  y = 0x1p-1022 * y;
  return eval_as_double(y);
}
inline double exp_inline(double_t x, double_t xtail, uint32_t sign_bias) restrict(cpu, amp) {
  uint32_t abstop;
  uint64_t ki, idx, top, sbits;
  double_t kd, z, r, r2, scale, tail, tmp;
  abstop = top12(x) & 0x7ff;
  if((abstop - top12(0x1p-54) >= top12(512.0) - top12(0x1p-54))) {
    if(abstop - top12(0x1p-54) >= 0x80000000) {
      double_t one = 1 ? 1.0 + x : 1.0;
      return sign_bias ? -one : one;
    }
    if(abstop >= top12(1024.0)) {
      if(asuint64(x) >> 63)
        return __math_uflow(sign_bias);
      else
        return __math_oflow(sign_bias);
    }
    abstop = 0;
  }
  z = __exp_data.invln2N * x;
  kd = eval_as_double(z + __exp_data.shift);
  ki = asuint64(kd);
  kd -= __exp_data.shift;
  r = x + kd * __exp_data.negln2hiN + kd * __exp_data.negln2loN;
  r += xtail;
  idx = 2 * (ki % (1 << 7));
  top = (ki + sign_bias) << (52 - 7);
  tail = asdouble(__exp_data.tab[(uint32_t)(idx)]);
  sbits = __exp_data.tab[(uint32_t)(idx + 1)] + top;
  r2 = r * r;
  tmp = tail + r + r2 * (__exp_data.poly[(uint32_t)(5 - 5)] + r * __exp_data.poly[(uint32_t)(6 - 5)]) +
        r2 * r2 * (__exp_data.poly[(uint32_t)(7 - 5)] + r * __exp_data.poly[(uint32_t)(8 - 5)]);
  if((abstop == 0))
    return specialcase(tmp, sbits, ki);
  scale = asdouble(sbits);
  return eval_as_double(scale + scale * tmp);
}
inline int checkint(uint64_t iy) restrict(cpu, amp) {
  int e = iy >> 52 & 0x7ff;
  if(e < 0x3ff)
    return 0;
  if(e > 0x3ff + 52)
    return 2;
  if(iy & ((uint64_t(1ULL) << (0x3ff + 52 - e)) - 1))
    return 0;
  if(iy & (uint64_t(1ULL) << (0x3ff + 52 - e)))
    return 1;
  return 2;
}
inline int zeroinfnan(uint64_t i) restrict(cpu, amp) {
  return 2 * i - 1 >= 2 * asuint64(__builtin_inff()) - 1;
}
inline double pow(double x, double y) restrict(cpu, amp) {
  uint32_t sign_bias = 0;
  uint64_t ix, iy;
  uint32_t topx, topy;
  ix = asuint64(x);
  iy = asuint64(y);
  topx = top12(x);
  topy = top12(y);
  if((topx - 0x001 >= 0x7ff - 0x001 || (topy & 0x7ff) - 0x3be >= 0x43e - 0x3be)) {
    if((zeroinfnan(iy))) {
      if(2 * iy == 0)
        return 0 ? x + y : 1.0;
      if(ix == asuint64(1.0))
        return 0 ? x + y : 1.0;
      if(2 * ix > 2 * asuint64(__builtin_inff()) || 2 * iy > 2 * asuint64(__builtin_inff()))
        return x + y;
      if(2 * ix == 2 * asuint64(1.0))
        return 1.0;
      if((2 * ix < 2 * asuint64(1.0)) == ! (iy >> 63))
        return 0.0;
      return y * y;
    }
    if((zeroinfnan(ix))) {
      double_t x2 = x * x;
      if(ix >> 63 && checkint(iy) == 1)
        x2 = -x2;
      return iy >> 63 ? fp_barrier(1 / x2) : x2;
    }
    if(ix >> 63) {
      int yint = checkint(iy);
      if(yint == 0)
        return __math_invalid(x);
      if(yint == 1)
        sign_bias = (0x800 << 7);
      ix &= uint64_t(0x7fffffffffffffffULL);
      topx &= 0x7ff;
    }
    if((topy & 0x7ff) - 0x3be >= 0x43e - 0x3be) {
      if(ix == asuint64(1.0))
        return 1.0;
      if((topy & 0x7ff) < 0x3be) {
        if(1)
          return ix > asuint64(1.0) ? 1.0 + y : 1.0 - y;
        else
          return 1.0;
      }
      return (ix > asuint64(1.0)) == (topy < 0x800) ? __math_oflow(0) : __math_uflow(0);
    }
    if(topx == 0) {
      ix = asuint64(x * 0x1p52);
      ix &= uint64_t(0x7fffffffffffffffULL);
      ix -= uint64_t(52ULL) << 52;
    }
  }
  double_t lo;
  double_t hi = log_inline(ix, &lo);
  double_t ehi, elo;
  double_t yhi = asdouble(iy & -uint64_t(1ULL) << 27);
  double_t ylo = y - yhi;
  double_t lhi = asdouble(asuint64(hi) & -uint64_t(1ULL) << 27);
  double_t llo = hi - lhi + lo;
  ehi = yhi * lhi;
  elo = ylo * lhi + y * llo;
  return exp_inline(ehi, elo, sign_bias);
}
}  // namespace _pow
using _pow::pow;

namespace _powf {
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */
/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

/*
 * Copyright (c) 2017-2018, Arm Limited.
 * SPDX-License-Identifier: MIT
 */

inline double_t log2_inline(uint32_t ix) restrict(cpu, amp) {
  double_t z, r, r2, r4, p, q, y, y0, invc, logc;
  uint32_t iz, top, tmp;
  int k, i;
  tmp = ix - 0x3f330000;
  i = (tmp >> (23 - 4)) % (1 << 4);
  top = tmp & 0xff800000;
  iz = ix - top;
  k = (int32_t)top >> (23 - 0);
  invc = __powf_log2_data.tab[(uint32_t)(i)].invc;
  logc = __powf_log2_data.tab[(uint32_t)(i)].logc;
  z = (double_t)asfloat(iz);
  r = z * invc - 1;
  y0 = logc + (double_t)k;
  r2 = r * r;
  y = __powf_log2_data.poly[(uint32_t)(0)] * r + __powf_log2_data.poly[(uint32_t)(1)];
  p = __powf_log2_data.poly[(uint32_t)(2)] * r + __powf_log2_data.poly[(uint32_t)(3)];
  r4 = r2 * r2;
  q = __powf_log2_data.poly[(uint32_t)(4)] * r + y0;
  q = p * r2 + q;
  y = y * r4 + q;
  return y;
}
inline float exp2_inline(double_t xd, uint32_t sign_bias) restrict(cpu, amp) {
  uint64_t ki, ski, t;
  double_t kd, z, r, r2, y, s;
  kd = eval_as_double(xd + __exp2f_data.shift_scaled);
  ki = asuint64(kd);
  kd -= __exp2f_data.shift_scaled;
  r = xd - kd;
  t = __exp2f_data.tab[(uint32_t)(ki % (1 << 5))];
  ski = ki + sign_bias;
  t += ski << (52 - 5);
  s = asdouble(t);
  z = __exp2f_data.poly[(uint32_t)(0)] * r + __exp2f_data.poly[(uint32_t)(1)];
  r2 = r * r;
  y = __exp2f_data.poly[(uint32_t)(2)] * r + 1;
  y = z * r2 + y;
  y = y * s;
  return eval_as_float(y);
}
inline int checkint(uint32_t iy) restrict(cpu, amp) {
  int e = iy >> 23 & 0xff;
  if(e < 0x7f)
    return 0;
  if(e > 0x7f + 23)
    return 2;
  if(iy & ((1 << (0x7f + 23 - e)) - 1))
    return 0;
  if(iy & (1 << (0x7f + 23 - e)))
    return 1;
  return 2;
}
inline int zeroinfnan(uint32_t ix) restrict(cpu, amp) {
  return 2 * ix - 1 >= 2u * 0x7f800000 - 1;
}
inline float powf(float x, float y) restrict(cpu, amp) {
  uint32_t sign_bias = 0;
  uint32_t ix, iy;
  ix = asuint(x);
  iy = asuint(y);
  if((ix - 0x00800000 >= 0x7f800000 - 0x00800000 || zeroinfnan(iy))) {
    if((zeroinfnan(iy))) {
      if(2 * iy == 0)
        return 0 ? x + y : 1.0f;
      if(ix == 0x3f800000)
        return 0 ? x + y : 1.0f;
      if(2 * ix > 2u * 0x7f800000 || 2 * iy > 2u * 0x7f800000)
        return x + y;
      if(2 * ix == 2 * 0x3f800000)
        return 1.0f;
      if((2 * ix < 2 * 0x3f800000) == ! (iy & 0x80000000))
        return 0.0f;
      return y * y;
    }
    if((zeroinfnan(ix))) {
      float_t x2 = x * x;
      if(ix & 0x80000000 && checkint(iy) == 1)
        x2 = -x2;
      return iy & 0x80000000 ? fp_barrierf(1 / x2) : x2;
    }
    if(ix & 0x80000000) {
      int yint = checkint(iy);
      if(yint == 0)
        return __math_invalidf(x);
      if(yint == 1)
        sign_bias = (1 << (5 + 11));
      ix &= 0x7fffffff;
    }
    if(ix < 0x00800000) {
      ix = asuint(x * 0x1p23f);
      ix &= 0x7fffffff;
      ix -= 23 << 23;
    }
  }
  double_t logx = log2_inline(ix);
  double_t ylogx = y * logx;
  if(((asuint64(ylogx) >> 47 & 0xffff) >= asuint64(126.0 * ((double)(1 << 0))) >> 47)) {
    if(ylogx > 0x1.fffffffd1d571p+6 * ((double)(1 << 0)))
      return __math_oflowf(sign_bias);
    if(ylogx <= -150.0 * ((double)(1 << 0)))
      return __math_uflowf(sign_bias);
  }
  return exp2_inline(ylogx, sign_bias);
}
}  // namespace _powf
using _powf::powf;

namespace _exp10 {
inline double exp10(double x) restrict(cpu, amp) {
  static constexpr double p10[] = {1e-15, 1e-14, 1e-13, 1e-12, 1e-11, 1e-10, 1e-9, 1e-8, 1e-7, 1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1, 1,
                                   1e1,   1e2,   1e3,   1e4,   1e5,   1e6,   1e7,  1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15};
  double n, y = modf(x, &n);
  uint64_t u = asuint64(n);
  if((u >> 52 & 0x7ff) < 0x3ff + 4) {
    if(! y)
      return p10[(int)n + 15];
    y = exp2(3.32192809488736234787031942948939 * y);
    return y * p10[(int)n + 15];
  }
  return pow(10.0, x);
};
}  // namespace _exp10
using _exp10::exp10;

namespace _exp10f {
inline float exp10f(float x) restrict(cpu, amp) {
  static constexpr float p10[] = {1e-7f, 1e-6f, 1e-5f, 1e-4f, 1e-3f, 1e-2f, 1e-1f, 1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7};
  float n, y = modff(x, &n);
  uint32_t u = asuint(n);
  if((u >> 23 & 0xff) < 0x7f + 3) {
    if(! y)
      return p10[(int)n + 7];
    y = exp2f(3.32192809488736234787031942948939f * y);
    return y * p10[(int)n + 7];
  }
  return exp2(3.32192809488736234787031942948939 * x);
};
}  // namespace _exp10f
using _exp10f::exp10f;

namespace _scalb {
/* origin: FreeBSD /usr/src/lib/msun/src/e_scalb.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline double scalb(double x, double fn) restrict(cpu, amp) {
  if(__isnan(x) || __isnan(fn))
    return x * fn;
  if(! __isfinite(fn)) {
    if(fn > 0.0)
      return x * fn;
    else
      return x / (-fn);
  }
  if(rint(fn) != fn)
    return (fn - fn) / (fn - fn);
  if(fn > 65000.0)
    return scalbn(x, 65000);
  if(-fn > 65000.0)
    return scalbn(x, -65000);
  return scalbn(x, (int)fn);
}
}  // namespace _scalb
using _scalb::scalb;

namespace _scalbf {
/* origin: FreeBSD /usr/src/lib/msun/src/e_scalbf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline float scalbf(float x, float fn) restrict(cpu, amp) {
  if(__isnan(x) || __isnan(fn))
    return x * fn;
  if(! __isfinite(fn)) {
    if(fn > 0.0f)
      return x * fn;
    else
      return x / (-fn);
  }
  if(rintf(fn) != fn)
    return (fn - fn) / (fn - fn);
  if(fn > 65000.0f)
    return scalbnf(x, 65000);
  if(-fn > 65000.0f)
    return scalbnf(x, -65000);
  return scalbnf(x, (int)fn);
}
}  // namespace _scalbf
using _scalbf::scalbf;

namespace _sin {
/* origin: FreeBSD /usr/src/lib/msun/src/k_sin.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __s1 = -1.66666666666666324348e-01, __s2 = 8.33333333332248946124e-03, __s3 = -1.98412698298579493134e-04, __s4 = 2.75573137070700676789e-06,
                        __s5 = -2.50507602534068634195e-08, __s6 = 1.58969099521155010221e-10;
inline double __sin(double x, double y, int iy) restrict(cpu, amp) {
  double_t z, r, v, w;
  z = x * x;
  w = z * z;
  r = __s2 + z * (__s3 + z * __s4) + z * w * (__s5 + z * __s6);
  v = z * x;
  if(iy == 0)
    return x + v * (__s1 + z * r);
  else
    return x - ((z * (0.5 * y - v * r) - y) - v * __s1);
}
}  // namespace _sin
using _sin::__sin;

namespace _cos {
/* origin: FreeBSD /usr/src/lib/msun/src/k_cos.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __c1 = 4.16666666666666019037e-02, __c2 = -1.38888888888741095749e-03, __c3 = 2.48015872894767294178e-05, __c4 = -2.75573143513906633035e-07,
                        __c5 = 2.08757232129817482790e-09, __c6 = -1.13596475577881948265e-11;
inline double __cos(double x, double y) restrict(cpu, amp) {
  double_t hz, z, r, w;
  z = x * x;
  w = z * z;
  r = z * (__c1 + z * (__c2 + z * __c3)) + w * w * (__c4 + z * (__c5 + z * __c6));
  hz = 0.5 * z;
  w = 1.0 - hz;
  return w + (((1.0 - w) - hz) + (z * r - x * y));
}
}  // namespace _cos
using _cos::__cos;

namespace _tan {
/* origin: FreeBSD /usr/src/lib/msun/src/k_tan.c */
/*
 * ====================================================
 * Copyright 2004 Sun Microsystems, Inc.  All Rights Reserved.
 *
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __t[] =
    {
        3.33333333333334091986e-01,
        1.33333333333201242699e-01,
        5.39682539762260521377e-02,
        2.18694882948595424599e-02,
        8.86323982359930005737e-03,
        3.59207910759131235356e-03,
        1.45620945432529025516e-03,
        5.88041240820264096874e-04,
        2.46463134818469906812e-04,
        7.81794442939557092300e-05,
        7.14072491382608190305e-05,
        -1.85586374855275456654e-05,
        2.59073051863633712884e-05,
    },
                        pio4 = 7.85398163397448278999e-01, pio4lo = 3.06161699786838301793e-17;
inline double __tan(double x, double y, int odd) restrict(cpu, amp) {
  double_t z, r, v, w, s, a;
  double w0, a0;
  uint32_t hx;
  int big, sign;
  do {
    (hx) = __dhi(x);
  } while(0);
  big = (hx & 0x7fffffff) >= 0x3FE59428;
  if(big) {
    sign = hx >> 31;
    if(sign) {
      x = -x;
      y = -y;
    }
    x = (pio4 - x) + (pio4lo - y);
    y = 0.0;
  }
  z = x * x;
  w = z * z;
  r = __t[1] + w * (__t[3] + w * (__t[5] + w * (__t[7] + w * (__t[9] + w * __t[11]))));
  v = z * (__t[2] + w * (__t[4] + w * (__t[6] + w * (__t[8] + w * (__t[10] + w * __t[12])))));
  s = z * x;
  r = y + z * (s * (r + v) + y) + s * __t[0];
  w = x + r;
  if(big) {
    s = 1 - 2 * odd;
    v = s - 2.0 * (x + (r - w * w / (w + s)));
    return sign ? -v : v;
  }
  if(! odd)
    return w;
  w0 = w;
  do {
    (w0) = __dmake((0), __dhi(w0));
  } while(0);
  v = r - (w0 - x);
  a0 = a = -1.0 / w;
  do {
    (a0) = __dmake((0), __dhi(a0));
  } while(0);
  return a0 + a * (1.0 + a0 * w0 + a0 * v);
}
}  // namespace _tan
using _tan::__tan;

namespace _sindf {
/* origin: FreeBSD /usr/src/lib/msun/src/k_sinf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __s1 = -0x15555554cbac77.0p-55, __s2 = 0x111110896efbb2.0p-59, __s3 = -0x1a00f9e2cae774.0p-65, __s4 = 0x16cd878c3b46a7.0p-71;
inline float __sindf(double x) restrict(cpu, amp) {
  double_t r, s, w, z;
  z = x * x;
  w = z * z;
  r = __s3 + z * __s4;
  s = z * x;
  return (x + s * (__s1 + z * __s2)) + s * w * r;
}
}  // namespace _sindf
using _sindf::__sindf;

namespace _cosdf {
/* origin: FreeBSD /usr/src/lib/msun/src/k_cosf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Debugged and optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __c0 = -0x1ffffffd0c5e81.0p-54, __c1 = 0x155553e1053a42.0p-57, __c2 = -0x16c087e80f1e27.0p-62, __c3 = 0x199342e0ee5069.0p-68;
inline float __cosdf(double x) restrict(cpu, amp) {
  double_t r, w, z;
  z = x * x;
  w = z * z;
  r = __c2 + z * __c3;
  return ((1.0 + z * __c0) + w * __c1) + (w * z) * r;
}
}  // namespace _cosdf
using _cosdf::__cosdf;

namespace _tandf {
/* origin: FreeBSD /usr/src/lib/msun/src/k_tanf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright 2004 Sun Microsystems, Inc.  All Rights Reserved.
 *
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double __t[] = {
    0x15554d3418c99f.0p-54,
    0x1112fd38999f72.0p-55,
    0x1b54c91d865afe.0p-57,
    0x191df3908c33ce.0p-58,
    0x185dadfcecf44e.0p-61,
    0x1362b9bf971bcd.0p-59,
};
inline float __tandf(double x, int odd) restrict(cpu, amp) {
  double_t z, r, w, s, t, u;
  z = x * x;
  r = __t[4] + z * __t[5];
  t = __t[2] + z * __t[3];
  w = z * z;
  s = z * x;
  u = __t[0] + z * __t[1];
  r = (x + s * u) + (s * w) * (t + w * r);
  return odd ? -1.0 / r : r;
}
}  // namespace _tandf
using _tandf::__tandf;

namespace _rem_pio2_large {
/* origin: FreeBSD /usr/src/lib/msun/src/k_rem_pio2.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr int init_jk[] = {3, 4, 4, 6};
inline constexpr int32_t ipio2[] = {
    0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7, 0x246E3A, 0x424DD2, 0xE00649,
    0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C, 0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B,
    0xBDF928, 0x3B1FF8, 0x97FFDE, 0x05980F, 0xEF2F11, 0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5,
    0xF17B3D, 0x0739F7, 0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E, 0xE61B08,
    0x659985, 0x5F14A0, 0x68408D, 0xFFD880, 0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B,
};
inline constexpr double PIo2[] = {
    1.57079625129699707031e+00,
    7.54978941586159635335e-08,
    5.39030252995776476554e-15,
    3.28200341580791294123e-22,
    1.27065575308067607349e-29,
    1.22933308981111328932e-36,
    2.73370053816464559624e-44,
    2.16741683877804819444e-51,
};
inline int __rem_pio2_large(double* x, double* y, int e0, int nx, int prec) restrict(cpu, amp) {
  int32_t jz, jx, jv, jp, jk, carry, n, iq[20], i, j, k, m, q0, ih;
  double z, fw, f[20], fq[20], q[20];
  jk = init_jk[prec];
  jp = jk;
  jx = nx - 1;
  jv = (e0 - 3) / 24;
  if(jv < 0)
    jv = 0;
  q0 = e0 - 24 * (jv + 1);
  j = jv - jx;
  m = jx + jk;
  for(i = 0; i <= m; i++, j++)
    f[i] = j < 0 ? 0.0 : (double)ipio2[j];
  for(i = 0; i <= jk; i++) {
    for(j = 0, fw = 0.0; j <= jx; j++)
      fw += x[j] * f[jx + i - j];
    q[i] = fw;
  }
  jz = jk;
  for(int recompute = 1; recompute;) {
    recompute = 0;
    for(i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
      fw = (double)(int32_t)(0x1p-24 * z);
      iq[i] = (int32_t)(z - 0x1p24 * fw);
      z = q[j - 1] + fw;
    }
    z = scalbn(z, q0);
    z -= 8.0 * floor(z * 0.125);
    n = (int32_t)z;
    z -= (double)n;
    ih = 0;
    if(q0 > 0) {
      i = iq[jz - 1] >> (24 - q0);
      n += i;
      iq[jz - 1] -= i << (24 - q0);
      ih = iq[jz - 1] >> (23 - q0);
    }
    else if(q0 == 0)
      ih = iq[jz - 1] >> 23;
    else if(z >= 0.5)
      ih = 2;
    if(ih > 0) {
      n += 1;
      carry = 0;
      for(i = 0; i < jz; i++) {
        j = iq[i];
        if(carry == 0) {
          if(j != 0) {
            carry = 1;
            iq[i] = 0x1000000 - j;
          }
        }
        else
          iq[i] = 0xffffff - j;
      }
      if(q0 > 0) {
        switch(q0) {
        case 1: iq[jz - 1] &= 0x7fffff; break;
        case 2: iq[jz - 1] &= 0x3fffff; break;
        }
      }
      if(ih == 2) {
        z = 1.0 - z;
        if(carry != 0)
          z -= scalbn(1.0, q0);
      }
    }
    if(z == 0.0) {
      j = 0;
      for(i = jz - 1; i >= jk; i--)
        j |= iq[i];
      if(j == 0) {
        for(k = 1; iq[jk - k] == 0; k++)
          ;
        for(i = jz + 1; i <= jz + k; i++) {
          f[jx + i] = (double)ipio2[jv + i];
          for(j = 0, fw = 0.0; j <= jx; j++)
            fw += x[j] * f[jx + i - j];
          q[i] = fw;
        }
        jz += k;
        recompute = 1;
        continue;
      }
    }
  }
  if(z == 0.0) {
    jz -= 1;
    q0 -= 24;
    while(iq[jz] == 0) {
      jz--;
      q0 -= 24;
    }
  }
  else {
    z = scalbn(z, -q0);
    if(z >= 0x1p24) {
      fw = (double)(int32_t)(0x1p-24 * z);
      iq[jz] = (int32_t)(z - 0x1p24 * fw);
      jz += 1;
      q0 += 24;
      iq[jz] = (int32_t)fw;
    }
    else
      iq[jz] = (int32_t)z;
  }
  fw = scalbn(1.0, q0);
  for(i = jz; i >= 0; i--) {
    q[i] = fw * (double)iq[i];
    fw *= 0x1p-24;
  }
  for(i = jz; i >= 0; i--) {
    for(fw = 0.0, k = 0; k <= jp && k <= jz - i; k++)
      fw += PIo2[k] * q[i + k];
    fq[jz - i] = fw;
  }
  switch(prec) {
  case 0:
    fw = 0.0;
    for(i = jz; i >= 0; i--)
      fw += fq[i];
    y[0] = ih == 0 ? fw : -fw;
    break;
  case 1:
  case 2:
    fw = 0.0;
    for(i = jz; i >= 0; i--)
      fw += fq[i];
    fw = (double)fw;
    y[0] = ih == 0 ? fw : -fw;
    fw = fq[0] - fw;
    for(i = 1; i <= jz; i++)
      fw += fq[i];
    y[1] = ih == 0 ? fw : -fw;
    break;
  case 3:
    for(i = jz; i > 0; i--) {
      fw = fq[i - 1] + fq[i];
      fq[i] += fq[i - 1] - fw;
      fq[i - 1] = fw;
    }
    for(i = jz; i > 1; i--) {
      fw = fq[i - 1] + fq[i];
      fq[i] += fq[i - 1] - fw;
      fq[i - 1] = fw;
    }
    for(fw = 0.0, i = jz; i >= 2; i--)
      fw += fq[i];
    if(ih == 0) {
      y[0] = fq[0];
      y[1] = fq[1];
      y[2] = fw;
    }
    else {
      y[0] = -fq[0];
      y[1] = -fq[1];
      y[2] = -fw;
    }
  }
  return n & 7;
}
}  // namespace _rem_pio2_large
using _rem_pio2_large::__rem_pio2_large;

namespace _rem_pio2 {
/* origin: FreeBSD /usr/src/lib/msun/src/e_rem_pio2.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Optimized by Bruce D. Evans.
 */
inline constexpr double toint = 1.5 / 2.22044604925031308085e-16, pio4 = 0x1.921fb54442d18p-1, invpio2 = 6.36619772367581382433e-01,
                        pio2_1 = 1.57079632673412561417e+00, pio2_1t = 6.07710050650619224932e-11, pio2_2 = 6.07710050630396597660e-11,
                        pio2_2t = 2.02226624879595063154e-21, pio2_3 = 2.02226624871116645580e-21, pio2_3t = 8.47842766036889956997e-32;
inline int __rem_pio2(double x, double* y) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double_t z, w, t, r, fn;
  double tx[3], ty[2];
  uint32_t ix;
  int sign, n, ex, ey, i;
  int medium = 0;
  sign = u >> 63;
  ix = u >> 32 & 0x7fffffff;
  if(ix <= 0x400f6a7a) {
    if((ix & 0xfffff) == 0x921fb)
      medium = 1;
    else if(ix <= 0x4002d97c) {
      if(! sign) {
        z = x - pio2_1;
        y[0] = z - pio2_1t;
        y[1] = (z - y[0]) - pio2_1t;
        return 1;
      }
      else {
        z = x + pio2_1;
        y[0] = z + pio2_1t;
        y[1] = (z - y[0]) + pio2_1t;
        return -1;
      }
    }
    else {
      if(! sign) {
        z = x - 2 * pio2_1;
        y[0] = z - 2 * pio2_1t;
        y[1] = (z - y[0]) - 2 * pio2_1t;
        return 2;
      }
      else {
        z = x + 2 * pio2_1;
        y[0] = z + 2 * pio2_1t;
        y[1] = (z - y[0]) + 2 * pio2_1t;
        return -2;
      }
    }
  }
  if(! medium && ix <= 0x401c463b) {
    if(ix <= 0x4015fdbc) {
      if(ix == 0x4012d97c)
        medium = 1;
      else if(! sign) {
        z = x - 3 * pio2_1;
        y[0] = z - 3 * pio2_1t;
        y[1] = (z - y[0]) - 3 * pio2_1t;
        return 3;
      }
      else {
        z = x + 3 * pio2_1;
        y[0] = z + 3 * pio2_1t;
        y[1] = (z - y[0]) + 3 * pio2_1t;
        return -3;
      }
    }
    else {
      if(ix == 0x401921fb)
        medium = 1;
      else if(! sign) {
        z = x - 4 * pio2_1;
        y[0] = z - 4 * pio2_1t;
        y[1] = (z - y[0]) - 4 * pio2_1t;
        return 4;
      }
      else {
        z = x + 4 * pio2_1;
        y[0] = z + 4 * pio2_1t;
        y[1] = (z - y[0]) + 4 * pio2_1t;
        return -4;
      }
    }
  }
  if(medium || ix < 0x413921fb) {
    fn = (double_t)x * invpio2 + toint - toint;
    n = (int32_t)fn;
    r = x - fn * pio2_1;
    w = fn * pio2_1t;
    if((r - w < -pio4)) {
      n--;
      fn--;
      r = x - fn * pio2_1;
      w = fn * pio2_1t;
    }
    else if((r - w > pio4)) {
      n++;
      fn++;
      r = x - fn * pio2_1;
      w = fn * pio2_1t;
    }
    y[0] = r - w;
    u = asuint64(y[0]);
    ey = u >> 52 & 0x7ff;
    ex = ix >> 20;
    if(ex - ey > 16) {
      t = r;
      w = fn * pio2_2;
      r = t - w;
      w = fn * pio2_2t - ((t - r) - w);
      y[0] = r - w;
      u = asuint64(y[0]);
      ey = u >> 52 & 0x7ff;
      if(ex - ey > 49) {
        t = r;
        w = fn * pio2_3;
        r = t - w;
        w = fn * pio2_3t - ((t - r) - w);
        y[0] = r - w;
      }
    }
    y[1] = (r - y[0]) - w;
    return n;
  }
  if(ix >= 0x7ff00000) {
    y[0] = y[1] = x - x;
    return 0;
  }
  u = asuint64(x);
  u &= (uint64_t)-1 >> 12;
  u |= (uint64_t)(0x3ff + 23) << 52;
  z = asdouble(u);
  for(i = 0; i < 2; i++) {
    tx[i] = (double)(int32_t)z;
    z = (z - tx[i]) * 0x1p24;
  }
  tx[i] = z;
  while(tx[i] == 0.0)
    i--;
  n = __rem_pio2_large(tx, ty, (int)(ix >> 20) - (0x3ff + 23), i + 1, 1);
  if(sign) {
    y[0] = -ty[0];
    y[1] = -ty[1];
    return -n;
  }
  y[0] = ty[0];
  y[1] = ty[1];
  return n;
}
}  // namespace _rem_pio2
using _rem_pio2::__rem_pio2;

namespace _rem_pio2f {
/* origin: FreeBSD /usr/src/lib/msun/src/e_rem_pio2f.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Debugged and optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */
inline constexpr double toint = 1.5 / 2.22044604925031308085e-16, pio4 = 0x1.921fb6p-1, invpio2 = 6.36619772367581382433e-01, pio2_1 = 1.57079631090164184570e+00,
                        pio2_1t = 1.58932547735281966916e-08;
inline int __rem_pio2f(float x, double* y) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  double tx[1], ty[1];
  double_t fn;
  uint32_t ix;
  int n, sign, e0;
  ix = u & 0x7fffffff;
  if(ix < 0x4dc90fdb) {
    fn = (double_t)x * invpio2 + toint - toint;
    n = (int32_t)fn;
    *y = x - fn * pio2_1 - fn * pio2_1t;
    if((*y < -pio4)) {
      n--;
      fn--;
      *y = x - fn * pio2_1 - fn * pio2_1t;
    }
    else if((*y > pio4)) {
      n++;
      fn++;
      *y = x - fn * pio2_1 - fn * pio2_1t;
    }
    return n;
  }
  if(ix >= 0x7f800000) {
    *y = x - x;
    return 0;
  }
  sign = u >> 31;
  e0 = (ix >> 23) - (0x7f + 23);
  u = ix - (e0 << 23);
  tx[0] = asfloat(u);
  n = __rem_pio2_large(tx, ty, e0, 1, 0);
  if(sign) {
    *y = -ty[0];
    return -n;
  }
  *y = ty[0];
  return n;
}
}  // namespace _rem_pio2f
using _rem_pio2f::__rem_pio2f;

namespace _sin {
/* origin: FreeBSD /usr/src/lib/msun/src/s_sin.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline double sin(double x) restrict(cpu, amp) {
  double y[2];
  uint32_t ix;
  unsigned n;
  do {
    (ix) = __dhi(x);
  } while(0);
  ix &= 0x7fffffff;
  if(ix <= 0x3fe921fb) {
    if(ix < 0x3e500000) {
      ((void)(ix < 0x00100000 ? x / 0x1p120f : x + 0x1p120f));
      return x;
    }
    return __sin(x, 0.0, 0);
  }
  if(ix >= 0x7ff00000)
    return x - x;
  n = __rem_pio2(x, y);
  switch(n & 3) {
  case 0: return __sin(y[0], y[1], 1);
  case 1: return __cos(y[0], y[1]);
  case 2: return -__sin(y[0], y[1], 1);
  default: return -__cos(y[0], y[1]);
  }
}
}  // namespace _sin
using _sin::sin;

namespace _cos {
/* origin: FreeBSD /usr/src/lib/msun/src/s_cos.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline double cos(double x) restrict(cpu, amp) {
  double y[2];
  uint32_t ix;
  unsigned n;
  do {
    (ix) = __dhi(x);
  } while(0);
  ix &= 0x7fffffff;
  if(ix <= 0x3fe921fb) {
    if(ix < 0x3e46a09e) {
      ((void)(x + 0x1p120f));
      return 1.0;
    }
    return __cos(x, 0);
  }
  if(ix >= 0x7ff00000)
    return x - x;
  n = __rem_pio2(x, y);
  switch(n & 3) {
  case 0: return __cos(y[0], y[1]);
  case 1: return -__sin(y[0], y[1], 1);
  case 2: return -__cos(y[0], y[1]);
  default: return __sin(y[0], y[1], 1);
  }
}
}  // namespace _cos
using _cos::cos;

namespace _tan {
/* origin: FreeBSD /usr/src/lib/msun/src/s_tan.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline double tan(double x) restrict(cpu, amp) {
  double y[2];
  uint32_t ix;
  unsigned n;
  do {
    (ix) = __dhi(x);
  } while(0);
  ix &= 0x7fffffff;
  if(ix <= 0x3fe921fb) {
    if(ix < 0x3e400000) {
      ((void)(ix < 0x00100000 ? x / 0x1p120f : x + 0x1p120f));
      return x;
    }
    return __tan(x, 0.0, 0);
  }
  if(ix >= 0x7ff00000)
    return x - x;
  n = __rem_pio2(x, y);
  return __tan(y[0], y[1], n & 1);
}
}  // namespace _tan
using _tan::tan;

namespace _sincos {
/* origin: FreeBSD /usr/src/lib/msun/src/s_sin.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline void sincos(double x, double* sin, double* cos) restrict(cpu, amp) {
  double y[2], s, c;
  uint32_t ix;
  unsigned n;
  do {
    (ix) = __dhi(x);
  } while(0);
  ix &= 0x7fffffff;
  if(ix <= 0x3fe921fb) {
    if(ix < 0x3e46a09e) {
      ((void)(ix < 0x00100000 ? x / 0x1p120f : x + 0x1p120f));
      *sin = x;
      *cos = 1.0;
      return;
    }
    *sin = __sin(x, 0.0, 0);
    *cos = __cos(x, 0.0);
    return;
  }
  if(ix >= 0x7ff00000) {
    *sin = *cos = x - x;
    return;
  }
  n = __rem_pio2(x, y);
  s = __sin(y[0], y[1], 1);
  c = __cos(y[0], y[1]);
  switch(n & 3) {
  case 0:
    *sin = s;
    *cos = c;
    break;
  case 1:
    *sin = c;
    *cos = -s;
    break;
  case 2:
    *sin = -s;
    *cos = -c;
    break;
  case 3:
  default:
    *sin = -c;
    *cos = s;
    break;
  }
}
}  // namespace _sincos
using _sincos::sincos;

namespace _sinf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_sinf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double s1pio2 = 1 * 1.57079632679489661923, s2pio2 = 2 * 1.57079632679489661923, s3pio2 = 3 * 1.57079632679489661923,
                        s4pio2 = 4 * 1.57079632679489661923;
inline float sinf(float x) restrict(cpu, amp) {
  double y;
  uint32_t ix;
  int n, sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix <= 0x3f490fda) {
    if(ix < 0x39800000) {
      ((void)(ix < 0x00800000 ? x / 0x1p120f : x + 0x1p120f));
      return x;
    }
    return __sindf(x);
  }
  if(ix <= 0x407b53d1) {
    if(ix <= 0x4016cbe3) {
      if(sign)
        return -__cosdf(x + s1pio2);
      else
        return __cosdf(x - s1pio2);
    }
    return __sindf(sign ? -(x + s2pio2) : -(x - s2pio2));
  }
  if(ix <= 0x40e231d5) {
    if(ix <= 0x40afeddf) {
      if(sign)
        return __cosdf(x + s3pio2);
      else
        return -__cosdf(x - s3pio2);
    }
    return __sindf(sign ? x + s4pio2 : x - s4pio2);
  }
  if(ix >= 0x7f800000)
    return x - x;
  n = __rem_pio2f(x, &y);
  switch(n & 3) {
  case 0: return __sindf(y);
  case 1: return __cosdf(y);
  case 2: return __sindf(-y);
  default: return -__cosdf(y);
  }
}
}  // namespace _sinf
using _sinf::sinf;

namespace _cosf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_cosf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double c1pio2 = 1 * 1.57079632679489661923, c2pio2 = 2 * 1.57079632679489661923, c3pio2 = 3 * 1.57079632679489661923,
                        c4pio2 = 4 * 1.57079632679489661923;
inline float cosf(float x) restrict(cpu, amp) {
  double y;
  uint32_t ix;
  unsigned n, sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix <= 0x3f490fda) {
    if(ix < 0x39800000) {
      ((void)(x + 0x1p120f));
      return 1.0f;
    }
    return __cosdf(x);
  }
  if(ix <= 0x407b53d1) {
    if(ix > 0x4016cbe3)
      return -__cosdf(sign ? x + c2pio2 : x - c2pio2);
    else {
      if(sign)
        return __sindf(x + c1pio2);
      else
        return __sindf(c1pio2 - x);
    }
  }
  if(ix <= 0x40e231d5) {
    if(ix > 0x40afeddf)
      return __cosdf(sign ? x + c4pio2 : x - c4pio2);
    else {
      if(sign)
        return __sindf(-x - c3pio2);
      else
        return __sindf(x - c3pio2);
    }
  }
  if(ix >= 0x7f800000)
    return x - x;
  n = __rem_pio2f(x, &y);
  switch(n & 3) {
  case 0: return __cosdf(y);
  case 1: return __sindf(-y);
  case 2: return -__cosdf(y);
  default: return __sindf(y);
  }
}
}  // namespace _cosf
using _cosf::cosf;

namespace _tanf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_tanf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double t1pio2 = 1 * 1.57079632679489661923, t2pio2 = 2 * 1.57079632679489661923, t3pio2 = 3 * 1.57079632679489661923,
                        t4pio2 = 4 * 1.57079632679489661923;
inline float tanf(float x) restrict(cpu, amp) {
  double y;
  uint32_t ix;
  unsigned n, sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix <= 0x3f490fda) {
    if(ix < 0x39800000) {
      ((void)(ix < 0x00800000 ? x / 0x1p120f : x + 0x1p120f));
      return x;
    }
    return __tandf(x, 0);
  }
  if(ix <= 0x407b53d1) {
    if(ix <= 0x4016cbe3)
      return __tandf((sign ? x + t1pio2 : x - t1pio2), 1);
    else
      return __tandf((sign ? x + t2pio2 : x - t2pio2), 0);
  }
  if(ix <= 0x40e231d5) {
    if(ix <= 0x40afeddf)
      return __tandf((sign ? x + t3pio2 : x - t3pio2), 1);
    else
      return __tandf((sign ? x + t4pio2 : x - t4pio2), 0);
  }
  if(ix >= 0x7f800000)
    return x - x;
  n = __rem_pio2f(x, &y);
  return __tandf(y, n & 1);
}
}  // namespace _tanf
using _tanf::tanf;

namespace _sincosf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_sinf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double s1pio2 = 1 * 1.57079632679489661923, s2pio2 = 2 * 1.57079632679489661923, s3pio2 = 3 * 1.57079632679489661923,
                        s4pio2 = 4 * 1.57079632679489661923;
inline void sincosf(float x, float* sin, float* cos) restrict(cpu, amp) {
  double y;
  float_t s, c;
  uint32_t ix;
  unsigned n, sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix <= 0x3f490fda) {
    if(ix < 0x39800000) {
      ((void)(ix < 0x00100000 ? x / 0x1p120f : x + 0x1p120f));
      *sin = x;
      *cos = 1.0f;
      return;
    }
    *sin = __sindf(x);
    *cos = __cosdf(x);
    return;
  }
  if(ix <= 0x407b53d1) {
    if(ix <= 0x4016cbe3) {
      if(sign) {
        *sin = -__cosdf(x + s1pio2);
        *cos = __sindf(x + s1pio2);
      }
      else {
        *sin = __cosdf(s1pio2 - x);
        *cos = __sindf(s1pio2 - x);
      }
      return;
    }
    *sin = -__sindf(sign ? x + s2pio2 : x - s2pio2);
    *cos = -__cosdf(sign ? x + s2pio2 : x - s2pio2);
    return;
  }
  if(ix <= 0x40e231d5) {
    if(ix <= 0x40afeddf) {
      if(sign) {
        *sin = __cosdf(x + s3pio2);
        *cos = -__sindf(x + s3pio2);
      }
      else {
        *sin = -__cosdf(x - s3pio2);
        *cos = __sindf(x - s3pio2);
      }
      return;
    }
    *sin = __sindf(sign ? x + s4pio2 : x - s4pio2);
    *cos = __cosdf(sign ? x + s4pio2 : x - s4pio2);
    return;
  }
  if(ix >= 0x7f800000) {
    *sin = *cos = x - x;
    return;
  }
  n = __rem_pio2f(x, &y);
  s = __sindf(y);
  c = __cosdf(y);
  switch(n & 3) {
  case 0:
    *sin = s;
    *cos = c;
    break;
  case 1:
    *sin = c;
    *cos = -s;
    break;
  case 2:
    *sin = -s;
    *cos = -c;
    break;
  case 3:
  default:
    *sin = -c;
    *cos = s;
    break;
  }
}
}  // namespace _sincosf
using _sincosf::sincosf;

namespace _atan {
/* origin: FreeBSD /usr/src/lib/msun/src/s_atan.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double atanhi[] = {
    4.63647609000806093515e-01,
    7.85398163397448278999e-01,
    9.82793723247329054082e-01,
    1.57079632679489655800e+00,
};
inline constexpr double atanlo[] = {
    2.26987774529616870924e-17,
    3.06161699786838301793e-17,
    1.39033110312309984516e-17,
    6.12323399573676603587e-17,
};
inline constexpr double aT[] = {
    3.33333333333329318027e-01,
    -1.99999999998764832476e-01,
    1.42857142725034663711e-01,
    -1.11111104054623557880e-01,
    9.09088713343650656196e-02,
    -7.69187620504482999495e-02,
    6.66107313738753120669e-02,
    -5.83357013379057348645e-02,
    4.97687799461593236017e-02,
    -3.65315727442169155270e-02,
    1.62858201153657823623e-02,
};
inline double atan(double x) restrict(cpu, amp) {
  double_t w, s1, s2, z;
  uint32_t ix, sign;
  int id;
  do {
    (ix) = __dhi(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x44100000) {
    if(__isnan(x))
      return x;
    z = atanhi[3] + 0x1p-120f;
    return sign ? -z : z;
  }
  if(ix < 0x3fdc0000) {
    if(ix < 0x3e400000) {
      if(ix < 0x00100000)
        ((void)((float)x));
      return x;
    }
    id = -1;
  }
  else {
    x = fabs(x);
    if(ix < 0x3ff30000) {
      if(ix < 0x3fe60000) {
        id = 0;
        x = (2.0 * x - 1.0) / (2.0 + x);
      }
      else {
        id = 1;
        x = (x - 1.0) / (x + 1.0);
      }
    }
    else {
      if(ix < 0x40038000) {
        id = 2;
        x = (x - 1.5) / (1.0 + 1.5 * x);
      }
      else {
        id = 3;
        x = -1.0 / x;
      }
    }
  }
  z = x * x;
  w = z * z;
  s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] + w * aT[10])))));
  s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
  if(id < 0)
    return x - x * (s1 + s2);
  z = atanhi[id] - (x * (s1 + s2) - atanlo[id] - x);
  return sign ? -z : z;
}
}  // namespace _atan
using _atan::atan;

namespace _atanf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_atanf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float atanhi[] = {
    4.6364760399e-01,
    7.8539812565e-01,
    9.8279368877e-01,
    1.5707962513e+00,
};
inline constexpr float atanlo[] = {
    5.0121582440e-09,
    3.7748947079e-08,
    3.4473217170e-08,
    7.5497894159e-08,
};
inline constexpr float aT[] = {
    3.3333328366e-01,
    -1.9999158382e-01,
    1.4253635705e-01,
    -1.0648017377e-01,
    6.1687607318e-02,
};
inline float atanf(float x) restrict(cpu, amp) {
  float_t w, s1, s2, z;
  uint32_t ix, sign;
  int id;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x4c800000) {
    if(__isnan(x))
      return x;
    z = atanhi[3] + 0x1p-120f;
    return sign ? -z : z;
  }
  if(ix < 0x3ee00000) {
    if(ix < 0x39800000) {
      if(ix < 0x00800000)
        ((void)(x * x));
      return x;
    }
    id = -1;
  }
  else {
    x = fabsf(x);
    if(ix < 0x3f980000) {
      if(ix < 0x3f300000) {
        id = 0;
        x = (2.0f * x - 1.0f) / (2.0f + x);
      }
      else {
        id = 1;
        x = (x - 1.0f) / (x + 1.0f);
      }
    }
    else {
      if(ix < 0x401c0000) {
        id = 2;
        x = (x - 1.5f) / (1.0f + 1.5f * x);
      }
      else {
        id = 3;
        x = -1.0f / x;
      }
    }
  }
  z = x * x;
  w = z * z;
  s1 = z * (aT[0] + w * (aT[2] + w * aT[4]));
  s2 = w * (aT[1] + w * aT[3]);
  if(id < 0)
    return x - x * (s1 + s2);
  z = atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x);
  return sign ? -z : z;
}
}  // namespace _atanf
using _atanf::atanf;

namespace _atan2 {
/* origin: FreeBSD /usr/src/lib/msun/src/e_atan2.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 */

inline constexpr double pi = 3.1415926535897931160E+00, pi_lo = 1.2246467991473531772E-16;
inline double atan2(double y, double x) restrict(cpu, amp) {
  double z;
  uint32_t m, lx, ly, ix, iy;
  if(__isnan(x) || __isnan(y))
    return x + y;
  do {
    (ix) = __dhi(x);
    (lx) = __dlo(x);
  } while(0);
  do {
    (iy) = __dhi(y);
    (ly) = __dlo(y);
  } while(0);
  if((ix - 0x3ff00000 | lx) == 0)
    return atan(y);
  m = ((iy >> 31) & 1) | ((ix >> 30) & 2);
  ix = ix & 0x7fffffff;
  iy = iy & 0x7fffffff;
  if((iy | ly) == 0) {
    switch(m) {
    case 0:
    case 1: return y;
    case 2: return pi;
    case 3: return -pi;
    }
  }
  if((ix | lx) == 0)
    return m & 1 ? -pi / 2 : pi / 2;
  if(ix == 0x7ff00000) {
    if(iy == 0x7ff00000) {
      switch(m) {
      case 0: return pi / 4;
      case 1: return -pi / 4;
      case 2: return 3 * pi / 4;
      case 3: return -3 * pi / 4;
      }
    }
    else {
      switch(m) {
      case 0: return 0.0;
      case 1: return -0.0;
      case 2: return pi;
      case 3: return -pi;
      }
    }
  }
  if(ix + (64 << 20) < iy || iy == 0x7ff00000)
    return m & 1 ? -pi / 2 : pi / 2;
  if((m & 2) && iy + (64 << 20) < ix)
    z = 0;
  else
    z = atan(fabs(y / x));
  switch(m) {
  case 0: return z;
  case 1: return -z;
  case 2: return pi - (z - pi_lo);
  default: return (z - pi_lo) - pi;
  }
}
}  // namespace _atan2
using _atan2::atan2;

namespace _atan2f {
/* origin: FreeBSD /usr/src/lib/msun/src/e_atan2f.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float pi = 3.1415927410e+00, pi_lo = -8.7422776573e-08;
inline float atan2f(float y, float x) restrict(cpu, amp) {
  float z;
  uint32_t m, ix, iy;
  if(__isnan(x) || __isnan(y))
    return x + y;
  do {
    (ix) = asuint(x);
  } while(0);
  do {
    (iy) = asuint(y);
  } while(0);
  if(ix == 0x3f800000)
    return atanf(y);
  m = ((iy >> 31) & 1) | ((ix >> 30) & 2);
  ix &= 0x7fffffff;
  iy &= 0x7fffffff;
  if(iy == 0) {
    switch(m) {
    case 0:
    case 1: return y;
    case 2: return pi;
    case 3: return -pi;
    }
  }
  if(ix == 0)
    return m & 1 ? -pi / 2 : pi / 2;
  if(ix == 0x7f800000) {
    if(iy == 0x7f800000) {
      switch(m) {
      case 0: return pi / 4;
      case 1: return -pi / 4;
      case 2: return 3 * pi / 4;
      case 3: return -3 * pi / 4;
      }
    }
    else {
      switch(m) {
      case 0: return 0.0f;
      case 1: return -0.0f;
      case 2: return pi;
      case 3: return -pi;
      }
    }
  }
  if(ix + (26 << 23) < iy || iy == 0x7f800000)
    return m & 1 ? -pi / 2 : pi / 2;
  if((m & 2) && iy + (26 << 23) < ix)
    z = 0.0;
  else
    z = atanf(fabsf(y / x));
  switch(m) {
  case 0: return z;
  case 1: return -z;
  case 2: return pi - (z - pi_lo);
  default: return (z - pi_lo) - pi;
  }
}
}  // namespace _atan2f
using _atan2f::atan2f;

namespace _asin {
/* origin: FreeBSD /usr/src/lib/msun/src/e_asin.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double pio2_hi = 1.57079632679489655800e+00, pio2_lo = 6.12323399573676603587e-17, pS0 = 1.66666666666666657415e-01,
                        pS1 = -3.25565818622400915405e-01, pS2 = 2.01212532134862925881e-01, pS3 = -4.00555345006794114027e-02, pS4 = 7.91534994289814532176e-04,
                        pS5 = 3.47933107596021167570e-05, qS1 = -2.40339491173441421878e+00, qS2 = 2.02094576023350569471e+00, qS3 = -6.88283971605453293030e-01,
                        qS4 = 7.70381505559019352791e-02;
inline double __r(double z) restrict(cpu, amp) {
  double_t p, q;
  p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
  q = 1.0 + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
  return p / q;
}
inline double asin(double x) restrict(cpu, amp) {
  double z, r, s;
  uint32_t hx, ix;
  do {
    (hx) = __dhi(x);
  } while(0);
  ix = hx & 0x7fffffff;
  if(ix >= 0x3ff00000) {
    uint32_t lx;
    do {
      (lx) = __dlo(x);
    } while(0);
    if((ix - 0x3ff00000 | lx) == 0)
      return x * pio2_hi + 0x1p-120f;
    return __builtin_nanf("");
  }
  if(ix < 0x3fe00000) {
    if(ix < 0x3e500000 && ix >= 0x00100000)
      return x;
    return x + x * __r(x * x);
  }
  z = (1 - fabs(x)) * 0.5;
  s = sqrt(z);
  r = __r(z);
  if(ix >= 0x3fef3333) {
    x = pio2_hi - (2 * (s + s * r) - pio2_lo);
  }
  else {
    double f, c;
    f = s;
    do {
      (f) = __dmake((0), __dhi(f));
    } while(0);
    c = (z - f * f) / (s + f);
    x = 0.5 * pio2_hi - (2 * s * r - (pio2_lo - 2 * c) - (0.5 * pio2_hi - 2 * f));
  }
  if(hx >> 31)
    return -x;
  return x;
}
}  // namespace _asin
using _asin::asin;

namespace _asinf {
/* origin: FreeBSD /usr/src/lib/msun/src/e_asinf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double pio2 = 1.570796326794896558e+00;
inline constexpr float pS0 = 1.6666586697e-01, pS1 = -4.2743422091e-02, pS2 = -8.6563630030e-03, qS1 = -7.0662963390e-01;
inline float __r(float z) restrict(cpu, amp) {
  float_t p, q;
  p = z * (pS0 + z * (pS1 + z * pS2));
  q = 1.0f + z * qS1;
  return p / q;
}
inline float asinf(float x) restrict(cpu, amp) {
  double s;
  float z;
  uint32_t hx, ix;
  do {
    (hx) = asuint(x);
  } while(0);
  ix = hx & 0x7fffffff;
  if(ix >= 0x3f800000) {
    if(ix == 0x3f800000)
      return x * pio2 + 0x1p-120f;
    return __builtin_nanf("");
  }
  if(ix < 0x3f000000) {
    if(ix < 0x39800000 && ix >= 0x00800000)
      return x;
    return x + x * __r(x * x);
  }
  z = (1 - fabsf(x)) * 0.5f;
  s = sqrt(z);
  x = pio2 - 2 * (s + s * __r(z));
  if(hx >> 31)
    return -x;
  return x;
}
}  // namespace _asinf
using _asinf::asinf;

namespace _acos {
/* origin: FreeBSD /usr/src/lib/msun/src/e_acos.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double pio2_hi = 1.57079632679489655800e+00, pio2_lo = 6.12323399573676603587e-17, pS0 = 1.66666666666666657415e-01,
                        pS1 = -3.25565818622400915405e-01, pS2 = 2.01212532134862925881e-01, pS3 = -4.00555345006794114027e-02, pS4 = 7.91534994289814532176e-04,
                        pS5 = 3.47933107596021167570e-05, qS1 = -2.40339491173441421878e+00, qS2 = 2.02094576023350569471e+00, qS3 = -6.88283971605453293030e-01,
                        qS4 = 7.70381505559019352791e-02;
inline double __r(double z) restrict(cpu, amp) {
  double_t p, q;
  p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
  q = 1.0 + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
  return p / q;
}
inline double acos(double x) restrict(cpu, amp) {
  double z, w, s, c, df;
  uint32_t hx, ix;
  do {
    (hx) = __dhi(x);
  } while(0);
  ix = hx & 0x7fffffff;
  if(ix >= 0x3ff00000) {
    uint32_t lx;
    do {
      (lx) = __dlo(x);
    } while(0);
    if((ix - 0x3ff00000 | lx) == 0) {
      if(hx >> 31)
        return 2 * pio2_hi + 0x1p-120f;
      return 0;
    }
    return __builtin_nanf("");
  }
  if(ix < 0x3fe00000) {
    if(ix <= 0x3c600000)
      return pio2_hi + 0x1p-120f;
    return pio2_hi - (x - (pio2_lo - x * __r(x * x)));
  }
  if(hx >> 31) {
    z = (1.0 + x) * 0.5;
    s = sqrt(z);
    w = __r(z) * s - pio2_lo;
    return 2 * (pio2_hi - (s + w));
  }
  z = (1.0 - x) * 0.5;
  s = sqrt(z);
  df = s;
  do {
    (df) = __dmake((0), __dhi(df));
  } while(0);
  c = (z - df * df) / (s + df);
  w = __r(z) * s + c;
  return 2 * (df + w);
}
}  // namespace _acos
using _acos::acos;

namespace _acosf {
/* origin: FreeBSD /usr/src/lib/msun/src/e_acosf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float pio2_hi = 1.5707962513e+00, pio2_lo = 7.5497894159e-08, pS0 = 1.6666586697e-01, pS1 = -4.2743422091e-02, pS2 = -8.6563630030e-03,
                       qS1 = -7.0662963390e-01;
inline float __r(float z) restrict(cpu, amp) {
  float_t p, q;
  p = z * (pS0 + z * (pS1 + z * pS2));
  q = 1.0f + z * qS1;
  return p / q;
}
inline float acosf(float x) restrict(cpu, amp) {
  float z, w, s, c, df;
  uint32_t hx, ix;
  do {
    (hx) = asuint(x);
  } while(0);
  ix = hx & 0x7fffffff;
  if(ix >= 0x3f800000) {
    if(ix == 0x3f800000) {
      if(hx >> 31)
        return 2 * pio2_hi + 0x1p-120f;
      return 0;
    }
    return __builtin_nanf("");
  }
  if(ix < 0x3f000000) {
    if(ix <= 0x32800000)
      return pio2_hi + 0x1p-120f;
    return pio2_hi - (x - (pio2_lo - x * __r(x * x)));
  }
  if(hx >> 31) {
    z = (1 + x) * 0.5f;
    s = sqrtf(z);
    w = __r(z) * s - pio2_lo;
    return 2 * (pio2_hi - (s + w));
  }
  z = (1 - x) * 0.5f;
  s = sqrtf(z);
  do {
    (hx) = asuint(s);
  } while(0);
  do {
    (df) = asfloat(hx & 0xfffff000);
  } while(0);
  c = (z - df * df) / (s + df);
  w = __r(z) * s + c;
  return 2 * (df + w);
}
}  // namespace _acosf
using _acosf::acosf;

namespace _sinh {
inline double sinh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  uint32_t w;
  double t, h, absx;
  h = 0.5;
  if(u >> 63)
    h = -h;
  u &= (uint64_t)-1 / 2;
  absx = asdouble(u);
  w = u >> 32;
  if(w < 0x40862e42) {
    t = expm1(absx);
    if(w < 0x3ff00000) {
      if(w < 0x3ff00000 - (26 << 20))
        return x;
      return h * (2 * t - t * t / (t + 1));
    }
    return h * (t + t / (t + 1));
  }
  t = __expo2(absx, 2 * h);
  return t;
}
}  // namespace _sinh
using _sinh::sinh;

namespace _sinhf {
inline float sinhf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t w;
  float t, h, absx;
  h = 0.5;
  if(u >> 31)
    h = -h;
  u &= 0x7fffffff;
  absx = asfloat(u);
  w = u;
  if(w < 0x42b17217) {
    t = expm1f(absx);
    if(w < 0x3f800000) {
      if(w < 0x3f800000 - (12 << 23))
        return x;
      return h * (2 * t - t * t / (t + 1));
    }
    return h * (t + t / (t + 1));
  }
  t = __expo2f(absx, 2 * h);
  return t;
}
}  // namespace _sinhf
using _sinhf::sinhf;

namespace _cosh {
inline double cosh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  uint32_t w;
  double t;
  u &= (uint64_t)-1 / 2;
  x = asdouble(u);
  w = u >> 32;
  if(w < 0x3fe62e42) {
    if(w < 0x3ff00000 - (26 << 20)) {
      ((void)(x + 0x1p120f));
      return 1;
    }
    t = expm1(x);
    return 1 + t * t / (2 * (1 + t));
  }
  if(w < 0x40862e42) {
    t = exp(x);
    return 0.5 * (t + 1 / t);
  }
  t = __expo2(x, 1.0);
  return t;
}
}  // namespace _cosh
using _cosh::cosh;

namespace _coshf {
inline float coshf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t w;
  float t;
  u &= 0x7fffffff;
  x = asfloat(u);
  w = u;
  if(w < 0x3f317217) {
    if(w < 0x3f800000 - (12 << 23)) {
      ((void)(x + 0x1p120f));
      return 1;
    }
    t = expm1f(x);
    return 1 + t * t / (2 * (1 + t));
  }
  if(w < 0x42b17217) {
    t = expf(x);
    return 0.5f * (t + 1 / t);
  }
  t = __expo2f(x, 1.0f);
  return t;
}
}  // namespace _coshf
using _coshf::coshf;

namespace _tanh {
inline double tanh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  uint32_t w;
  int sign;
  double_t t;
  sign = u >> 63;
  u &= (uint64_t)-1 / 2;
  x = asdouble(u);
  w = u >> 32;
  if(w > 0x3fe193ea) {
    if(w > 0x40340000) {
      t = __isnan(x) ? x : 1;
    }
    else {
      t = expm1(2 * x);
      t = 1 - 2 / (t + 2);
    }
  }
  else if(w > 0x3fd058ae) {
    t = expm1(2 * x);
    t = t / (t + 2);
  }
  else if(w >= 0x00100000) {
    t = expm1(-2 * x);
    t = -t / (t + 2);
  }
  else {
    ((void)((float)x));
    t = x;
  }
  return sign ? -t : t;
}
}  // namespace _tanh
using _tanh::tanh;

namespace _tanhf {
inline float tanhf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t w;
  int sign;
  float t;
  sign = u >> 31;
  u &= 0x7fffffff;
  x = asfloat(u);
  w = u;
  if(w > 0x3f0c9f54) {
    if(w > 0x41200000) {
      t = __isnan(x) ? x : 1;
    }
    else {
      t = expm1f(2 * x);
      t = 1 - 2 / (t + 2);
    }
  }
  else if(w > 0x3e82c578) {
    t = expm1f(2 * x);
    t = t / (t + 2);
  }
  else if(w >= 0x00800000) {
    t = expm1f(-2 * x);
    t = -t / (t + 2);
  }
  else {
    ((void)(x * x));
    t = x;
  }
  return sign ? -t : t;
}
}  // namespace _tanhf
using _tanhf::tanhf;

namespace _asinh {
inline double asinh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  unsigned e = u >> 52 & 0x7ff;
  unsigned s = u >> 63;
  u &= (uint64_t)-1 / 2;
  x = asdouble(u);
  if(e >= 0x3ff + 26) {
    x = log(x) + 0.693147180559945309417232121458176568;
  }
  else if(e >= 0x3ff + 1) {
    x = log(2 * x + 1 / (sqrt(x * x + 1) + x));
  }
  else if(e >= 0x3ff - 26) {
    x = log1p(x + x * x / (sqrt(x * x + 1) + 1));
  }
  else {
    ((void)(x + 0x1p120f));
  }
  return s ? -x : x;
}
}  // namespace _asinh
using _asinh::asinh;

namespace _asinhf {
inline float asinhf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  uint32_t i = u & 0x7fffffff;
  unsigned s = u >> 31;
  u = i;
  x = asfloat(u);
  if(i >= 0x3f800000 + (12 << 23)) {
    x = logf(x) + 0.693147180559945309417232121458176568f;
  }
  else if(i >= 0x3f800000 + (1 << 23)) {
    x = logf(2 * x + 1 / (sqrtf(x * x + 1) + x));
  }
  else if(i >= 0x3f800000 - (12 << 23)) {
    x = log1pf(x + x * x / (sqrtf(x * x + 1) + 1));
  }
  else {
    ((void)(x + 0x1p120f));
  }
  return s ? -x : x;
}
}  // namespace _asinhf
using _asinhf::asinhf;

namespace _acosh {
inline double acosh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  unsigned e = u >> 52;
  if(e < 0x3ff + 1)
    return log1p(x - 1 + sqrt((x - 1) * (x - 1) + 2 * (x - 1)));
  if(e < 0x3ff + 26)
    return log(2 * x - 1 / (x + sqrt(x * x - 1)));
  if(e & 0x800)
    return __builtin_nanf("");
  return log(x) + 0.693147180559945309417232121458176568;
}
}  // namespace _acosh
using _acosh::acosh;

namespace _acoshf {
inline float acoshf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  if(u < 0x3f800000 + (1 << 23))
    return log1pf(x - 1 + sqrtf((x - 1) * (x - 1) + 2 * (x - 1)));
  if(u < 0x3f800000 + (12 << 23))
    return logf(2 * x - 1 / (x + sqrtf(x * x - 1)));
  if(u & 0x80000000)
    return __builtin_nanf("");
  return logf(x) + 0.693147180559945309417232121458176568f;
}
}  // namespace _acoshf
using _acoshf::acoshf;

namespace _atanh {
inline double atanh(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  unsigned e = u >> 52 & 0x7ff;
  unsigned s = u >> 63;
  double_t y;
  u &= (uint64_t)-1 / 2;
  y = asdouble(u);
  if(e < 0x3ff - 1) {
    if(e < 0x3ff - 32) {
      if(e == 0)
        ((void)((float)y));
    }
    else {
      y = 0.5 * log1p(2 * y + 2 * y * y / (1 - y));
    }
  }
  else {
    y = 0.5 * log1p(2 * (y / (1 - y)));
  }
  return s ? -y : y;
}
}  // namespace _atanh
using _atanh::atanh;

namespace _atanhf {
inline float atanhf(float x) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  unsigned s = u >> 31;
  float_t y;
  u &= 0x7fffffff;
  y = asfloat(u);
  if(u < 0x3f800000 - (1 << 23)) {
    if(u < 0x3f800000 - (32 << 23)) {
      if(u < (1 << 23))
        ((void)((float)(y * y)));
    }
    else {
      y = 0.5f * log1pf(2 * y + 2 * y * y / (1 - y));
    }
  }
  else {
    y = u > 0x3f800000 ? __builtin_nanf("") : 0.5f * log1pf(2 * (y / (1 - y)));
  }
  return s ? -y : y;
}
}  // namespace _atanhf
using _atanhf::atanhf;

namespace _cbrt {
/* origin: FreeBSD /usr/src/lib/msun/src/s_cbrt.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Optimized by Bruce D. Evans.
 */

inline constexpr uint32_t __b1 = 715094163, __b2 = 696219795;
inline constexpr double __p0 = 1.87595182427177009643, __p1 = -1.88497979543377169875, __p2 = 1.621429720105354466140, __p3 = -0.758397934778766047437,
                        __p4 = 0.145996192886612446982;
inline double cbrt(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double_t r, s, t, w;
  uint32_t hx = u >> 32 & 0x7fffffff;
  if(hx >= 0x7ff00000)
    return x + x;
  if(hx < 0x00100000) {
    u = asuint64(x * 0x1p54);
    hx = u >> 32 & 0x7fffffff;
    if(hx == 0)
      return x;
    hx = hx / 3 + __b2;
  }
  else
    hx = hx / 3 + __b1;
  u &= uint64_t(1ULL) << 63;
  u |= (uint64_t)hx << 32;
  t = asdouble(u);
  r = (t * t) * (t / x);
  t = t * ((__p0 + r * (__p1 + r * __p2)) + ((r * r) * r) * (__p3 + r * __p4));
  u = asuint64(t);
  u = (u + 0x80000000) & uint64_t(0xffffffffc0000000ULL);
  t = asdouble(u);
  s = t * t;
  r = x / s;
  w = t + t;
  r = (r - t) / (w + r);
  t = t + t * r;
  return t;
}
}  // namespace _cbrt
using _cbrt::cbrt;

namespace _cbrtf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_cbrtf.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Debugged and optimized by Bruce D. Evans.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr unsigned __b1 = 709958130, __b2 = 642849266;
inline float cbrtf(float x) restrict(cpu, amp) {
  double_t r, __t;
  uint32_t u = asuint(x);
  uint32_t hx = u & 0x7fffffff;
  if(hx >= 0x7f800000)
    return x + x;
  if(hx < 0x00800000) {
    if(hx == 0)
      return x;
    u = asuint(x * 0x1p24f);
    hx = u & 0x7fffffff;
    hx = hx / 3 + __b2;
  }
  else
    hx = hx / 3 + __b1;
  u &= 0x80000000;
  u |= hx;
  __t = asfloat(u);
  r = __t * __t * __t;
  __t = __t * ((double_t)x + x + r) / (x + r + r);
  r = __t * __t * __t;
  __t = __t * ((double_t)x + x + r) / (x + r + r);
  return __t;
}
}  // namespace _cbrtf
using _cbrtf::cbrtf;

namespace _erf {
/* origin: FreeBSD /usr/src/lib/msun/src/s_erf.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr double erx = 8.45062911510467529297e-01, efx8 = 1.02703333676410069053e+00, pp0 = 1.28379167095512558561e-01, pp1 = -3.25042107247001499370e-01,
                        pp2 = -2.84817495755985104766e-02, pp3 = -5.77027029648944159157e-03, pp4 = -2.37630166566501626084e-05, qq1 = 3.97917223959155352819e-01,
                        qq2 = 6.50222499887672944485e-02, qq3 = 5.08130628187576562776e-03, qq4 = 1.32494738004321644526e-04, qq5 = -3.96022827877536812320e-06,
                        pa0 = -2.36211856075265944077e-03, pa1 = 4.14856118683748331666e-01, pa2 = -3.72207876035701323847e-01, pa3 = 3.18346619901161753674e-01,
                        pa4 = -1.10894694282396677476e-01, pa5 = 3.54783043256182359371e-02, pa6 = -2.16637559486879084300e-03, qa1 = 1.06420880400844228286e-01,
                        qa2 = 5.40397917702171048937e-01, qa3 = 7.18286544141962662868e-02, qa4 = 1.26171219808761642112e-01, qa5 = 1.36370839120290507362e-02,
                        qa6 = 1.19844998467991074170e-02, ra0 = -9.86494403484714822705e-03, ra1 = -6.93858572707181764372e-01, ra2 = -1.05586262253232909814e+01,
                        ra3 = -6.23753324503260060396e+01, ra4 = -1.62396669462573470355e+02, ra5 = -1.84605092906711035994e+02, ra6 = -8.12874355063065934246e+01,
                        ra7 = -9.81432934416914548592e+00, sa1 = 1.96512716674392571292e+01, sa2 = 1.37657754143519042600e+02, sa3 = 4.34565877475229228821e+02,
                        sa4 = 6.45387271733267880336e+02, sa5 = 4.29008140027567833386e+02, sa6 = 1.08635005541779435134e+02, sa7 = 6.57024977031928170135e+00,
                        sa8 = -6.04244152148580987438e-02, rb0 = -9.86494292470009928597e-03, rb1 = -7.99283237680523006574e-01, rb2 = -1.77579549177547519889e+01,
                        rb3 = -1.60636384855821916062e+02, rb4 = -6.37566443368389627722e+02, rb5 = -1.02509513161107724954e+03, rb6 = -4.83519191608651397019e+02,
                        sb1 = 3.03380607434824582924e+01, sb2 = 3.25792512996573918826e+02, sb3 = 1.53672958608443695994e+03, sb4 = 3.19985821950859553908e+03,
                        sb5 = 2.55305040643316442583e+03, sb6 = 4.74528541206955367215e+02, sb7 = -2.24409524465858183362e+01;
inline double erfc1(double x) restrict(cpu, amp) {
  double_t s, __p, __q;
  s = fabs(x) - 1;
  __p = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s * pa6)))));
  __q = 1 + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 + s * qa6)))));
  return 1 - erx - __p / __q;
}
inline double erfc2(uint32_t ix, double x) restrict(cpu, amp) {
  double_t s, __r, __s;
  double z;
  if(ix < 0x3ff40000)
    return erfc1(x);
  x = fabs(x);
  s = 1 / (x * x);
  if(ix < 0x4006db6d) {
    __r = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 + s * ra7))))));
    __s = 1.0 + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * sa8)))))));
  }
  else {
    __r = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s * rb6)))));
    __s = 1.0 + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s * (sb6 + s * sb7))))));
  }
  z = x;
  do {
    (z) = __dmake((0), __dhi(z));
  } while(0);
  return exp(-z * z - 0.5625) * exp((z - x) * (z + x) + __r / __s) / x;
}
inline double erf(double x) restrict(cpu, amp) {
  double r, s, z, y;
  uint32_t ix;
  int sign;
  do {
    (ix) = __dhi(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x7ff00000) {
    return 1 - 2 * sign + 1 / x;
  }
  if(ix < 0x3feb0000) {
    if(ix < 0x3e300000) {
      return 0.125 * (8 * x + efx8 * x);
    }
    z = x * x;
    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
    s = 1.0 + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
    y = r / s;
    return x + x * y;
  }
  if(ix < 0x40180000)
    y = 1 - erfc2(ix, x);
  else
    y = 1 - 0x1p-1022;
  return sign ? -y : y;
}
inline double erfc(double x) restrict(cpu, amp) {
  double r, s, z, y;
  uint32_t ix;
  int sign;
  do {
    (ix) = __dhi(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x7ff00000) {
    return 2 * sign + 1 / x;
  }
  if(ix < 0x3feb0000) {
    if(ix < 0x3c700000)
      return 1.0 - x;
    z = x * x;
    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
    s = 1.0 + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
    y = r / s;
    if(sign || ix < 0x3fd00000) {
      return 1.0 - (x + x * y);
    }
    return 0.5 - (x - 0.5 + x * y);
  }
  if(ix < 0x403c0000) {
    return sign ? 2 - erfc2(ix, x) : erfc2(ix, x);
  }
  return sign ? 2 - 0x1p-1022 : 0x1p-1022 * 0x1p-1022;
}
}  // namespace _erf
using _erf::erf;
using _erf::erfc;

namespace _erff {
/* origin: FreeBSD /usr/src/lib/msun/src/s_erff.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float erx = 8.4506291151e-01, efx8 = 1.0270333290e+00, pp0 = 1.2837916613e-01, pp1 = -3.2504209876e-01, pp2 = -2.8481749818e-02,
                       pp3 = -5.7702702470e-03, pp4 = -2.3763017452e-05, qq1 = 3.9791721106e-01, qq2 = 6.5022252500e-02, qq3 = 5.0813062117e-03,
                       qq4 = 1.3249473704e-04, qq5 = -3.9602282413e-06, pa0 = -2.3621185683e-03, pa1 = 4.1485610604e-01, pa2 = -3.7220788002e-01,
                       pa3 = 3.1834661961e-01, pa4 = -1.1089469492e-01, pa5 = 3.5478305072e-02, pa6 = -2.1663755178e-03, qa1 = 1.0642088205e-01,
                       qa2 = 5.4039794207e-01, qa3 = 7.1828655899e-02, qa4 = 1.2617121637e-01, qa5 = 1.3637083583e-02, qa6 = 1.1984500103e-02,
                       ra0 = -9.8649440333e-03, ra1 = -6.9385856390e-01, ra2 = -1.0558626175e+01, ra3 = -6.2375331879e+01, ra4 = -1.6239666748e+02,
                       ra5 = -1.8460508728e+02, ra6 = -8.1287437439e+01, ra7 = -9.8143291473e+00, sa1 = 1.9651271820e+01, sa2 = 1.3765776062e+02,
                       sa3 = 4.3456588745e+02, sa4 = 6.4538726807e+02, sa5 = 4.2900814819e+02, sa6 = 1.0863500214e+02, sa7 = 6.5702495575e+00,
                       sa8 = -6.0424413532e-02, rb0 = -9.8649431020e-03, rb1 = -7.9928326607e-01, rb2 = -1.7757955551e+01, rb3 = -1.6063638306e+02,
                       rb4 = -6.3756646729e+02, rb5 = -1.0250950928e+03, rb6 = -4.8351919556e+02, sb1 = 3.0338060379e+01, sb2 = 3.2579251099e+02,
                       sb3 = 1.5367296143e+03, sb4 = 3.1998581543e+03, sb5 = 2.5530502930e+03, sb6 = 4.7452853394e+02, sb7 = -2.2440952301e+01;
inline float erfc1(float x) restrict(cpu, amp) {
  float_t s, __p, __q;
  s = fabsf(x) - 1;
  __p = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s * pa6)))));
  __q = 1 + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 + s * qa6)))));
  return 1 - erx - __p / __q;
}
inline float erfc2(uint32_t ix, float x) restrict(cpu, amp) {
  float_t s, __r, __s;
  float z;
  if(ix < 0x3fa00000)
    return erfc1(x);
  x = fabsf(x);
  s = 1 / (x * x);
  if(ix < 0x4036db6d) {
    __r = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 + s * ra7))))));
    __s = 1.0f + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * sa8)))))));
  }
  else {
    __r = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s * rb6)))));
    __s = 1.0f + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s * (sb6 + s * sb7))))));
  }
  do {
    (ix) = asuint(x);
  } while(0);
  do {
    (z) = asfloat(ix & 0xffffe000);
  } while(0);
  return expf(-z * z - 0.5625f) * expf((z - x) * (z + x) + __r / __s) / x;
}
inline float erff(float x) restrict(cpu, amp) {
  float r, s, z, y;
  uint32_t ix;
  int sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x7f800000) {
    return 1 - 2 * sign + 1 / x;
  }
  if(ix < 0x3f580000) {
    if(ix < 0x31800000) {
      return 0.125f * (8 * x + efx8 * x);
    }
    z = x * x;
    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
    s = 1 + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
    y = r / s;
    return x + x * y;
  }
  if(ix < 0x40c00000)
    y = 1 - erfc2(ix, x);
  else
    y = 1 - 0x1p-120f;
  return sign ? -y : y;
}
inline float erfcf(float x) restrict(cpu, amp) {
  float r, s, z, y;
  uint32_t ix;
  int sign;
  do {
    (ix) = asuint(x);
  } while(0);
  sign = ix >> 31;
  ix &= 0x7fffffff;
  if(ix >= 0x7f800000) {
    return 2 * sign + 1 / x;
  }
  if(ix < 0x3f580000) {
    if(ix < 0x23800000)
      return 1.0f - x;
    z = x * x;
    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
    s = 1.0f + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
    y = r / s;
    if(sign || ix < 0x3e800000)
      return 1.0f - (x + x * y);
    return 0.5f - (x - 0.5f + x * y);
  }
  if(ix < 0x41e00000) {
    return sign ? 2 - erfc2(ix, x) : erfc2(ix, x);
  }
  return sign ? 2 - 0x1p-120f : 0x1p-120f * 0x1p-120f;
}
}  // namespace _erff
using _erff::erff;
using _erff::erfcf;

namespace _lgamma_r {
/* origin: FreeBSD /usr/src/lib/msun/src/e_lgamma_r.c */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 */

inline constexpr double pi = 3.14159265358979311600e+00, a0 = 7.72156649015328655494e-02, a1 = 3.22467033424113591611e-01, a2 = 6.73523010531292681824e-02,
                        a3 = 2.05808084325167332806e-02, a4 = 7.38555086081402883957e-03, a5 = 2.89051383673415629091e-03, a6 = 1.19270763183362067845e-03,
                        a7 = 5.10069792153511336608e-04, a8 = 2.20862790713908385557e-04, a9 = 1.08011567247583939954e-04, a10 = 2.52144565451257326939e-05,
                        a11 = 4.48640949618915160150e-05, tc = 1.46163214496836224576e+00, tf = -1.21486290535849611461e-01, tt = -3.63867699703950536541e-18,
                        t0 = 4.83836122723810047042e-01, t1 = -1.47587722994593911752e-01, t2 = 6.46249402391333854778e-02, t3 = -3.27885410759859649565e-02,
                        t4 = 1.79706750811820387126e-02, t5 = -1.03142241298341437450e-02, t6 = 6.10053870246291332635e-03, t7 = -3.68452016781138256760e-03,
                        t8 = 2.25964780900612472250e-03, t9 = -1.40346469989232843813e-03, t10 = 8.81081882437654011382e-04, t11 = -5.38595305356740546715e-04,
                        t12 = 3.15632070903625950361e-04, t13 = -3.12754168375120860518e-04, t14 = 3.35529192635519073543e-04, u0 = -7.72156649015328655494e-02,
                        u1 = 6.32827064025093366517e-01, u2 = 1.45492250137234768737e+00, u3 = 9.77717527963372745603e-01, u4 = 2.28963728064692451092e-01,
                        u5 = 1.33810918536787660377e-02, v1 = 2.45597793713041134822e+00, v2 = 2.12848976379893395361e+00, v3 = 7.69285150456672783825e-01,
                        v4 = 1.04222645593369134254e-01, v5 = 3.21709242282423911810e-03, s0 = -7.72156649015328655494e-02, s1 = 2.14982415960608852501e-01,
                        s2 = 3.25778796408930981787e-01, s3 = 1.46350472652464452805e-01, s4 = 2.66422703033638609560e-02, s5 = 1.84028451407337715652e-03,
                        s6 = 3.19475326584100867617e-05, r1 = 1.39200533467621045958e+00, r2 = 7.21935547567138069525e-01, r3 = 1.71933865632803078993e-01,
                        r4 = 1.86459191715652901344e-02, r5 = 7.77942496381893596434e-04, r6 = 7.32668430744625636189e-06, w0 = 4.18938533204672725052e-01,
                        w1 = 8.33333333333329678849e-02, w2 = -2.77777777728775536470e-03, w3 = 7.93650558643019558500e-04, w4 = -5.95187557450339963135e-04,
                        w5 = 8.36339918996282139126e-04, w6 = -1.63092934096575273989e-03;
inline double sin_pi(double x) restrict(cpu, amp) {
  int n;
  x = 2.0 * (x * 0.5 - floor(x * 0.5));
  n = (int)(x * 4.0);
  n = (n + 1) / 2;
  x -= n * 0.5f;
  x *= pi;
  switch(n) {
  default:
  case 0: return __sin(x, 0.0, 0);
  case 1: return __cos(x, 0.0);
  case 2: return __sin(-x, 0.0, 0);
  case 3: return -__cos(x, 0.0);
  }
}
inline double __lgamma_r(double x, int* signgamp) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double_t t, y, z, nadj, p, p1, p2, p3, q, r, w;
  uint32_t ix;
  int sign, i;
  *signgamp = 1;
  sign = u >> 63;
  ix = u >> 32 & 0x7fffffff;
  if(ix >= 0x7ff00000)
    return x * x;
  if(ix < (0x3ff - 70) << 20) {
    if(sign) {
      x = -x;
      *signgamp = -1;
    }
    return -log(x);
  }
  if(sign) {
    x = -x;
    t = sin_pi(x);
    if(t == 0.0)
      return __builtin_inff();
    if(t > 0.0)
      *signgamp = -1;
    else
      t = -t;
    nadj = log(pi / (t * x));
  }
  if((ix == 0x3ff00000 || ix == 0x40000000) && (uint32_t)u == 0)
    r = 0;
  else if(ix < 0x40000000) {
    if(ix <= 0x3feccccc) {
      r = -log(x);
      if(ix >= 0x3FE76944) {
        y = 1.0 - x;
        i = 0;
      }
      else if(ix >= 0x3FCDA661) {
        y = x - (tc - 1.0);
        i = 1;
      }
      else {
        y = x;
        i = 2;
      }
    }
    else {
      r = 0.0;
      if(ix >= 0x3FFBB4C3) {
        y = 2.0 - x;
        i = 0;
      }
      else if(ix >= 0x3FF3B4C4) {
        y = x - tc;
        i = 1;
      }
      else {
        y = x - 1.0;
        i = 2;
      }
    }
    switch(i) {
    case 0:
      z = y * y;
      p1 = a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * a10))));
      p2 = z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 + z * a11)))));
      p = y * p1 + p2;
      r += (p - 0.5 * y);
      break;
    case 1:
      z = y * y;
      w = z * y;
      p1 = t0 + w * (t3 + w * (t6 + w * (t9 + w * t12)));
      p2 = t1 + w * (t4 + w * (t7 + w * (t10 + w * t13)));
      p3 = t2 + w * (t5 + w * (t8 + w * (t11 + w * t14)));
      p = z * p1 - (tt - w * (p2 + y * p3));
      r += tf + p;
      break;
    case 2:
      p1 = y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 + y * u5)))));
      p2 = 1.0 + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y * v5))));
      r += -0.5 * y + p1 / p2;
    }
  }
  else if(ix < 0x40200000) {
    i = (int)x;
    y = x - (double)i;
    p = y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 + y * s6))))));
    q = 1.0 + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 + y * r6)))));
    r = 0.5 * y + p / q;
    z = 1.0;
    switch(i) {
    case 7: z *= y + 6.0;
    case 6: z *= y + 5.0;
    case 5: z *= y + 4.0;
    case 4: z *= y + 3.0;
    case 3:
      z *= y + 2.0;
      r += log(z);
      break;
    }
  }
  else if(ix < 0x43900000) {
    t = log(x);
    z = 1.0 / x;
    y = z * z;
    w = w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 + y * w6)))));
    r = (x - 0.5) * (t - 1.0) + w;
  }
  else
    r = x * (log(x) - 1.0);
  if(sign)
    r = nadj - r;
  return r;
};
}  // namespace _lgamma_r
using _lgamma_r::__lgamma_r;

namespace _lgammaf_r {
/* origin: FreeBSD /usr/src/lib/msun/src/e_lgammaf_r.c */
/*
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

inline constexpr float pi = 3.1415927410e+00, a0 = 7.7215664089e-02, a1 = 3.2246702909e-01, a2 = 6.7352302372e-02, a3 = 2.0580807701e-02, a4 = 7.3855509982e-03,
                       a5 = 2.8905137442e-03, a6 = 1.1927076848e-03, a7 = 5.1006977446e-04, a8 = 2.2086278477e-04, a9 = 1.0801156895e-04, a10 = 2.5214456400e-05,
                       a11 = 4.4864096708e-05, tc = 1.4616321325e+00, tf = -1.2148628384e-01, tt = 6.6971006518e-09, t0 = 4.8383611441e-01, t1 = -1.4758771658e-01,
                       t2 = 6.4624942839e-02, t3 = -3.2788541168e-02, t4 = 1.7970675603e-02, t5 = -1.0314224288e-02, t6 = 6.1005386524e-03, t7 = -3.6845202558e-03,
                       t8 = 2.2596477065e-03, t9 = -1.4034647029e-03, t10 = 8.8108185446e-04, t11 = -5.3859531181e-04, t12 = 3.1563205994e-04,
                       t13 = -3.1275415677e-04, t14 = 3.3552918467e-04, u0 = -7.7215664089e-02, u1 = 6.3282704353e-01, u2 = 1.4549225569e+00, u3 = 9.7771751881e-01,
                       u4 = 2.2896373272e-01, u5 = 1.3381091878e-02, v1 = 2.4559779167e+00, v2 = 2.1284897327e+00, v3 = 7.6928514242e-01, v4 = 1.0422264785e-01,
                       v5 = 3.2170924824e-03, s0 = -7.7215664089e-02, s1 = 2.1498242021e-01, s2 = 3.2577878237e-01, s3 = 1.4635047317e-01, s4 = 2.6642270386e-02,
                       s5 = 1.8402845599e-03, s6 = 3.1947532989e-05, r1 = 1.3920053244e+00, r2 = 7.2193557024e-01, r3 = 1.7193385959e-01, r4 = 1.8645919859e-02,
                       r5 = 7.7794247773e-04, r6 = 7.3266842264e-06, w0 = 4.1893854737e-01, w1 = 8.3333335817e-02, w2 = -2.7777778450e-03, w3 = 7.9365057172e-04,
                       w4 = -5.9518753551e-04, w5 = 8.3633989561e-04, w6 = -1.6309292987e-03;
inline float sin_pi(float x) restrict(cpu, amp) {
  double_t y;
  int n;
  x = 2 * (x * 0.5f - floorf(x * 0.5f));
  n = (int)(x * 4);
  n = (n + 1) / 2;
  y = x - n * 0.5f;
  y *= 3.14159265358979323846;
  switch(n) {
  default:
  case 0: return __sindf(y);
  case 1: return __cosdf(y);
  case 2: return __sindf(-y);
  case 3: return -__cosdf(y);
  }
}
inline float __lgammaf_r(float x, int* signgamp) restrict(cpu, amp) {
  uint32_t u = asuint(x);
  float t, y, z, nadj, p, p1, p2, p3, q, r, w;
  uint32_t ix;
  int i, sign;
  *signgamp = 1;
  sign = u >> 31;
  ix = u & 0x7fffffff;
  if(ix >= 0x7f800000)
    return x * x;
  if(ix < 0x35000000) {
    if(sign) {
      *signgamp = -1;
      x = -x;
    }
    return -logf(x);
  }
  if(sign) {
    x = -x;
    t = sin_pi(x);
    if(t == 0.0f)
      return __builtin_inff();
    if(t > 0.0f)
      *signgamp = -1;
    else
      t = -t;
    nadj = logf(pi / (t * x));
  }
  if(ix == 0x3f800000 || ix == 0x40000000)
    r = 0;
  else if(ix < 0x40000000) {
    if(ix <= 0x3f666666) {
      r = -logf(x);
      if(ix >= 0x3f3b4a20) {
        y = 1.0f - x;
        i = 0;
      }
      else if(ix >= 0x3e6d3308) {
        y = x - (tc - 1.0f);
        i = 1;
      }
      else {
        y = x;
        i = 2;
      }
    }
    else {
      r = 0.0f;
      if(ix >= 0x3fdda618) {
        y = 2.0f - x;
        i = 0;
      }
      else if(ix >= 0x3F9da620) {
        y = x - tc;
        i = 1;
      }
      else {
        y = x - 1.0f;
        i = 2;
      }
    }
    switch(i) {
    case 0:
      z = y * y;
      p1 = a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * a10))));
      p2 = z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 + z * a11)))));
      p = y * p1 + p2;
      r += p - 0.5f * y;
      break;
    case 1:
      z = y * y;
      w = z * y;
      p1 = t0 + w * (t3 + w * (t6 + w * (t9 + w * t12)));
      p2 = t1 + w * (t4 + w * (t7 + w * (t10 + w * t13)));
      p3 = t2 + w * (t5 + w * (t8 + w * (t11 + w * t14)));
      p = z * p1 - (tt - w * (p2 + y * p3));
      r += (tf + p);
      break;
    case 2:
      p1 = y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 + y * u5)))));
      p2 = 1.0f + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y * v5))));
      r += -0.5f * y + p1 / p2;
    }
  }
  else if(ix < 0x41000000) {
    i = (int)x;
    y = x - (float)i;
    p = y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 + y * s6))))));
    q = 1.0f + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 + y * r6)))));
    r = 0.5f * y + p / q;
    z = 1.0f;
    switch(i) {
    case 7: z *= y + 6.0f;
    case 6: z *= y + 5.0f;
    case 5: z *= y + 4.0f;
    case 4: z *= y + 3.0f;
    case 3:
      z *= y + 2.0f;
      r += logf(z);
      break;
    }
  }
  else if(ix < 0x5c800000) {
    t = logf(x);
    z = 1.0f / x;
    y = z * z;
    w = w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 + y * w6)))));
    r = (x - 0.5f) * (t - 1.0f) + w;
  }
  else
    r = x * (logf(x) - 1.0f);
  if(sign)
    r = nadj - r;
  return r;
};
}  // namespace _lgammaf_r
using _lgammaf_r::__lgammaf_r;

namespace _tgamma {
inline constexpr double pi = 3.141592653589793238462643383279502884;
inline double sinpi(double x) restrict(cpu, amp) {
  int n;
  x = x * 0.5;
  x = 2 * (x - floor(x));
  n = 4 * x;
  n = (n + 1) / 2;
  x -= n * 0.5;
  x *= pi;
  switch(n) {
  default:
  case 0: return __sin(x, 0, 0);
  case 1: return __cos(x, 0);
  case 2: return __sin(-x, 0, 0);
  case 3: return -__cos(x, 0);
  }
}
inline constexpr double gmhalf = 5.524680040776729583740234375;
inline constexpr double Snum[12 + 1] = {
    23531376880.410759688572007674451636754734846804940,
    42919803642.649098768957899047001988850926355848959,
    35711959237.355668049440185451547166705960488635843,
    17921034426.037209699919755754458931112671403265390,
    6039542586.3520280050642916443072979210699388420708,
    1439720407.3117216736632230727949123939715485786772,
    248874557.86205415651146038641322942321632125127801,
    31426415.585400194380614231628318205362874684987640,
    2876370.6289353724412254090516208496135991145378768,
    186056.26539522349504029498971604569928220784236328,
    8071.6720023658162106380029022722506138218516325024,
    210.82427775157934587250973392071336271166969580291,
    2.5066282746310002701649081771338373386264310793408,
};
inline constexpr double Sden[12 + 1] = {
    0,
    39916800,
    120543840,
    150917976,
    105258076,
    45995730,
    13339535,
    2637558,
    357423,
    32670,
    1925,
    66,
    1,
};
inline constexpr double fact[] = {
    1,
    1,
    2,
    6,
    24,
    120,
    720,
    5040.0,
    40320.0,
    362880.0,
    3628800.0,
    39916800.0,
    479001600.0,
    6227020800.0,
    87178291200.0,
    1307674368000.0,
    20922789888000.0,
    355687428096000.0,
    6402373705728000.0,
    121645100408832000.0,
    2432902008176640000.0,
    51090942171709440000.0,
    1124000727777607680000.0,
};
inline double __s(double x) restrict(cpu, amp) {
  double_t num = 0, den = 0;
  int i;
  if(x < 8)
    for(i = 12; i >= 0; i--) {
      num = num * x + Snum[i];
      den = den * x + Sden[i];
    }
  else
    for(i = 0; i <= 12; i++) {
      num = num / x + Snum[i];
      den = den / x + Sden[i];
    }
  return num / den;
}
inline double tgamma(double x) restrict(cpu, amp) {
  uint64_t u = asuint64(x);
  double absx, y;
  double_t dy, z, r;
  uint32_t ix = u >> 32 & 0x7fffffff;
  int sign = u >> 63;
  if(ix >= 0x7ff00000)
    return x + __builtin_inff();
  if(ix < (0x3ff - 54) << 20)
    return 1 / x;
  if(x == floor(x)) {
    if(sign)
      return __builtin_nanf("");
    if(x <= sizeof fact / sizeof *fact)
      return fact[(int)x - 1];
  }
  if(ix >= 0x40670000) {
    if(sign) {
      ((void)((float)(0x1p-126 / x)));
      if(floor(x) * 0.5 == floor(x * 0.5))
        return 0;
      return -0.0;
    }
    x *= 0x1p1023;
    return x;
  }
  absx = sign ? -x : x;
  y = absx + gmhalf;
  if(absx > gmhalf) {
    dy = y - absx;
    dy -= gmhalf;
  }
  else {
    dy = y - gmhalf;
    dy -= absx;
  }
  z = absx - 0.5;
  r = __s(absx) * exp(-y);
  if(x < 0) {
    r = -pi / (sinpi(absx) * absx * r);
    dy = -dy;
    z = -z;
  }
  r += dy * (gmhalf + 0.5) * r / y;
  z = pow(y, 0.5 * z);
  y = r * z * z;
  return y;
}
}  // namespace _tgamma
using _tgamma::tgamma;

namespace _tgammaf {
inline float tgammaf(float x) restrict(cpu, amp) {
  return tgamma(x);
}
}  // namespace _tgammaf
using _tgammaf::tgammaf;

}  // namespace __libm
}  // namespace details
}  // namespace Concurrency

#pragma clang diagnostic pop
