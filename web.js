mergeInto(LibraryManager.library, {
  zx_place_web_zone__deps: ["$lengthBytesUTF8", "$stringToUTF8"],
  zx_place_web_zone(out, size) {
    const zone = Intl.DateTimeFormat().resolvedOptions().timeZone;
    if (!zone || lengthBytesUTF8(zone) >= size) {
      return 0;
    }
    stringToUTF8(zone, out, size);
    return 1;
  }
});
