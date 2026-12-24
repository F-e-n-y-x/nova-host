/**
 * @file src/platform/linux/nova_seat.c
 * @brief Makes the virtual display's compositor read input from seat-nova.
 *
 * Preloaded into labwc only. libseat's "noop" backend always names the desktop's seat (seat0), and
 * wlroots reads every input device of that seat, so the desktop's own mouse and keyboard would work in
 * the stream too. seat-nova only holds the devices Nova creates (61-nova-host-vd-seat.rules).
 */
struct libseat;

__attribute__((visibility("default"))) const char *libseat_seat_name(struct libseat *seat) {
  (void) seat;
  return "seat-nova";
}
