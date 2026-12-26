#include "SystemChrono/SystemChrono.h"

#include <assert.h>
#include <string.h>
#include <type_traits>

#if defined(ESP_PLATFORM)
#include <esp_timer.h>
#endif

using namespace SystemChrono;

static int64_t nowUs = 0;
static unsigned clockReads = 0;

#if defined(ESP_PLATFORM)
int64_t esp_timer_get_time() {
  ++clockReads;
  return nowUs;
}
#endif

#if defined(ARDUINO)
uint8_t fakeSreg = 0;
static unsigned maskCalls = 0;

void noInterrupts() {
  ++maskCalls;
  fakeSreg &= 0x7f;
}

void interrupts() {
  ++maskCalls;
  fakeSreg |= 0x80;
}

uint32_t micros() {
#if defined(ESP_PLATFORM)
  assert(false && "ESP32 must use esp_timer_get_time()");
#elif defined(ARDUINO_ARCH_AVR)
  assert((fakeSreg & 0x80) == 0);
  fakeSreg = 0;  // Clobber flags to distinguish full restoration from a simple enable.
#endif
  ++clockReads;
  return static_cast<uint32_t>(nowUs);
}
#endif

static void checkClock() {
  // Run first in a fresh process. Only micros() truncates these samples to 32 bits.
  const int64_t samples[] = {4294967294LL, 4294967295LL, 4294967296LL, 4294967296LL, 4294967297LL};
  for (int64_t sample : samples) {
    nowUs = sample;
#if defined(ARDUINO)
    const uint8_t entry = (sample & 1) ? 0xa5 : 0x25;
    fakeSreg = entry;
#endif
    const unsigned before = clockReads;
    assert(micros64() == sample);
    assert(clockReads == before + 1);
#if defined(ARDUINO)
    assert(fakeSreg == entry);
    assert(maskCalls == 0);  // Catch even a transient enable followed by another disable.
#endif
  }
#if defined(ARDUINO)
  fakeSreg = 0x25;  // Caller already holds a critical section.
#endif
  assert(millis64() == nowUs / 1000);
#if defined(ARDUINO)
  assert(fakeSreg == 0x25);
#endif

  char buf[TIME_FORMAT_BUFFER_SIZE];
  assert(formatTimeTo(0, nullptr, sizeof(buf)).code == Err::INVALID_CONFIG);
  assert(formatTimeTo(0, buf, 0).code == Err::INVALID_CONFIG);
  assert(formatTimeTo(0, buf, sizeof(buf) - 1).code == Err::INVALID_CONFIG);
  assert(buf[0] == '\0');
  assert(formatTimeTo(-3723456789LL, buf, sizeof(buf)).ok());
  assert(strcmp(buf, "-1:02:03.456") == 0);
  assert(formatTimeTo(INT64_MIN, buf, sizeof(buf)).ok());
  assert(strcmp(buf, "-2562047788:00:54.775") == 0);
  assert(formatTimeTo(36000000000LL, buf, sizeof(buf)).ok());
  assert(strcmp(buf, "10:00:00.000") == 0);
  assert(formatNowTo(buf, sizeof(buf)).ok());
  assert(strcmp(buf, "1:11:34.967") == 0);
#if defined(ARDUINO)
  assert(formatTime(nowUs) == buf);
  assert(formatNow() == buf);
#endif
}

template <typename Timer>
static void checkRounding(int64_t unitUs) {
  Timer negative(-1);
  Timer assigned;
  assigned = -1;
  assert(negative == -1 && assigned == -1);
  ++nowUs;
  assert(negative == 0 && assigned == 0);
  nowUs += unitUs - 2;
  assert(negative == 0 && assigned == 0);
  ++nowUs;
  assert(negative == 0 && assigned == 0);

  Timer original(0);
  nowUs += unitUs / 2;
  const auto adjusted = original - 1;
  Timer copy(original);
  copy -= 1;
  const auto restored = adjusted + 1;
  Timer inverse(copy);
  inverse += 1;
  assert(original == 0 && adjusted == 0 && copy == 0);
  assert(restored == 0 && inverse == 0);
  nowUs += unitUs / 2;
  assert(original == 1 && adjusted == 0 && copy == 0);
  assert(restored == 1 && inverse == 1);
  nowUs += unitUs;
  assert(original == 2 && adjusted == 1 && copy == 1);
  assert(restored == 2 && inverse == 2);
}

template <typename Timer, typename Offset>
static void checkOffset(Timer& t, Offset value) {
  using T = typename std::remove_const<Timer>::type;
  static_assert(std::is_same<decltype(t + value), T>::value, "addition must return a timer");
  static_assert(std::is_same<decltype(t - value), T>::value, "subtraction must return a timer");

  // Compare to independent copies using the original saturating compound operations.
  T plus(t), minus(t);
  plus += static_cast<int64_t>(value);
  minus -= static_cast<int64_t>(value);
  assert((t + value) == plus);
  assert((t - value) == minus);
}

// Call the non-member overloads directly so conversion to the signed
// member operators cannot hide an overly broad forwarding template.
template <typename Offset, typename T>
auto forwardsPlus(const T& t)
    -> decltype(operator+(t, Offset{}), std::true_type{});
template <typename Offset>
std::false_type forwardsPlus(...);
template <typename Offset, typename T>
auto forwardsMinus(const T& t)
    -> decltype(operator-(t, Offset{}), std::true_type{});
template <typename Offset>
std::false_type forwardsMinus(...);

template <typename Timer>
static void checkOperands(Timer& t) {
  using T = typename std::remove_const<Timer>::type;
  static_assert(std::is_same<decltype(t + 1), T>::value, "literal +");
  static_assert(std::is_same<decltype(t - 1), T>::value, "literal -");
  static_assert(std::is_same<decltype(t + int64_t{1}), T>::value, "int64_t +");
  static_assert(std::is_same<decltype(t - int64_t{1}), T>::value, "int64_t -");
  static_assert(decltype(forwardsPlus<int>(t))::value && decltype(forwardsMinus<int>(t))::value,
                "ordinary integer offsets must forward");
  static_assert(!decltype(forwardsPlus<uint64_t>(t))::value &&
                    !decltype(forwardsMinus<uint64_t>(t))::value,
                "unsigned 64-bit offsets could exceed INT64_MAX");
  static_assert(!decltype(forwardsPlus<double>(t))::value &&
                    !decltype(forwardsMinus<double>(t))::value,
                "floating-point offsets must not forward");

  const uint32_t largest = UINT32_MAX;
  checkOffset(t, 1);
  checkOffset(t, true);
  checkOffset(t, char{1});
  checkOffset(t, wchar_t{1});
  checkOffset(t, char16_t{1});
  checkOffset(t, char32_t{1});
  checkOffset(t, int32_t{-3});
  checkOffset(t, largest);
  checkOffset(t, INT64_MIN);
  checkOffset(t, INT64_MAX);
}

template <typename T>
static void checkArithmetic(int64_t unitUs) {
  using SignedOperator = T (T::*)(int64_t) const;
  static_assert(std::is_same<decltype(&T::operator+), SignedOperator>::value, "signed +");
  static_assert(std::is_same<decltype(&T::operator-), SignedOperator>::value, "signed -");
  T t(2);
  const T& readOnly = t;
  checkOperands(t);
  checkOperands(readOnly);
  // Verify saturation independently of the compound operators used by copies.
  assert((t + INT64_MAX) == INT64_MAX / unitUs);
  assert((t - INT64_MIN) == INT64_MAX / unitUs);
  assert((t - INT64_MAX) == (nowUs - INT64_MAX) / unitUs);
  assert((t + INT64_MIN) == (nowUs - INT64_MAX) / unitUs);
  const unsigned before = clockReads;
  const auto plus = t + 1;
  const auto minus = t - 1;
  assert(clockReads == before);
  assert(plus == 3 && minus == 1 && t == 2);
  nowUs += unitUs;
  assert(plus == 4 && minus == 2 && t == 3);
  assert(t >= 3);
  t = 0;
  t += 1;
  assert(t == 1);
  t -= 1;
  assert(t == 0);
  t = plus;
  assert(t == 4);
}

int main() {
  static_assert(std::is_same<elapsedMicros64, ElapsedMicros64>::value, "microsecond alias");
  static_assert(std::is_same<elapsedMillis64, ElapsedMillis64>::value, "millisecond alias");
  static_assert(std::is_same<elapsedSeconds64, ElapsedSeconds64>::value, "second alias");
  checkClock();
  checkRounding<ElapsedMillis64>(1000);
  checkRounding<ElapsedSeconds64>(1000000);
  checkArithmetic<ElapsedMicros64>(1);
  checkArithmetic<ElapsedMillis64>(1000);
  checkArithmetic<ElapsedSeconds64>(1000000);
#if defined(ARDUINO)
  assert(maskCalls == 0 && fakeSreg == 0x25);
#endif
}
