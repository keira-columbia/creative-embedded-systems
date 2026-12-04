#include "BeforeYouLeave/Rules.h"
#include <cassert>
int main() {
  assert(recommend({5, 80, 1, false}) == 7);   // coat, scarf, umbrella
  assert(recommend({25, 0, 6, false}) == 24);  // hat and sunglasses
  assert(recommend({18, 70, 4, false}) == 28); // umbrella, hat, sunglasses
  assert(recommend({20, 90, 1, true}) ==
         0); // storm warning, not umbrella advice
  assert(recommend({20, 0, 1, false}) == 0);
  assert(recommend({15, 39, 2.9, false}) == 0);
  assert(recommend({8, 40, 3, false}) == 29);
  assert(recommend({10, 0, 1.7, false, true}) ==
         17); // cold + sunny, low UV: coat + glasses
  assert(recommend({10, 0, 1.7, false, false}) ==
         1); // no sunshine flag: coat only
  assert(recommend({5, 0, 1, false, true}) == 19); // coat + scarf + glasses
  assert(recommend({15, 0, 0, false, false}) ==
         0); // coat threshold is strictly below 15
}
