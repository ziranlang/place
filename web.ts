/** The browser supplies its timezone; lookup and aliases execute in ZX. */
export function prepare() {
  return {
    call(_request: string): string {
      const zone = Intl.DateTimeFormat().resolvedOptions().timeZone;
      return JSON.stringify(zone ? { zone, tables: "bundled" } : { missing: true });
    },
    dispose() {}
  };
}
