/* Stable per-file identity for user Payload runtime state. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* "p" followed by a 64-bit FNV-1a digest and a NUL terminator. */
#define MAX_PAYLOAD_IDENTITY_SIZE 18
#define MAX_PAYLOAD_PATH_SIZE 1024

/* Kraken Mount's upstream PS5 release uses this ELF basename. */
static inline bool max_payload_is_kraken_mount_filename(const char *filename) {
  static const char expected[] = "kraken-mount.elf";
  if (!filename)
    return false;
  const char *base = strrchr(filename, '/');
  base = base ? base + 1 : filename;
  if (strlen(base) != sizeof(expected) - 1)
    return false;
  for (size_t i = 0; i < sizeof(expected) - 1; ++i) {
    char c = base[i];
    if (c >= 'A' && c <= 'Z')
      c = (char)(c - 'A' + 'a');
    if (c != expected[i])
      return false;
  }
  return true;
}

/* ShellUI sandbox aliases must identify the same file as the private loader. */
static inline bool max_payload_canonical_path(const char *path, char *out,
                                                size_t out_sz) {
  if (!path || path[0] != '/' || !out || !out_sz)
    return false;
  if (strncmp(path, "/user/data/", 11) == 0)
    path += 5;
  const bool usb = strncmp(path, "/usb", 4) == 0 &&
                   path[4] >= '0' && path[4] <= '3' && path[5] == '/';
  const size_t prefix = usb ? 4 : 0;
  const size_t length = strlen(path);
  if (prefix + length >= out_sz)
    return false;
  if (usb)
    memcpy(out, "/mnt", prefix);
  memcpy(out + prefix, path, length + 1);
  return true;
}

/* Treat the internal Beast HEN payload directory as trusted for Kraken Mount's
 * default autostart; removable USB payloads still require an explicit marker. */
static inline bool max_payload_is_internal_payload_path(const char *path) {
  char canonical[MAX_PAYLOAD_PATH_SIZE];
  if (!max_payload_canonical_path(path, canonical, sizeof(canonical)))
    return false;
  static const char *const prefixes[] = {
      "/data/MaxHEN/payloads/", "/data/maxhen/payloads/"};
  for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
    const size_t length = strlen(prefixes[i]);
    if (strncmp(canonical, prefixes[i], length) == 0)
      return true;
  }
  return false;
}

static inline bool max_payload_identity_from_path(const char *path,
                                                    char *out,
                                                    size_t out_sz) {
  if (!path || !path[0] || !out || out_sz < MAX_PAYLOAD_IDENTITY_SIZE)
    return false;

  char canonical[MAX_PAYLOAD_PATH_SIZE];
  if (!max_payload_canonical_path(path, canonical, sizeof(canonical)))
    return false;

  uint64_t hash = UINT64_C(14695981039346656037);
  for (const unsigned char *p = (const unsigned char *)canonical; *p; ++p) {
    hash ^= *p;
    hash *= UINT64_C(1099511628211);
  }

  static const char kHex[] = "0123456789abcdef";
  out[0] = 'p';
  for (size_t i = 0; i < 16; ++i)
    out[i + 1] = kHex[(hash >> ((15 - i) * 4)) & 0x0f];
  out[17] = '\0';
  return true;
}
