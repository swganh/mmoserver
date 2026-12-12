// Site settings: edit these, nothing else needs changing.
window.REBELLION = {
  // The portal's status endpoint on the game VM. While this can't be reached
  // (VM stopped, servers down) the page shows the galaxy as offline and hides
  // the sign-in buttons.
  statusUrl: "https://portal.swg-rebellion.com/api/status",

  // The account portal. Normally the status answer says where it is; this is
  // the fallback.
  portalUrl: "https://portal.swg-rebellion.com",

  forumUrl: "https://swg-rebellion.com/forum/",
  githubUrl: "https://github.com/obi-two/mmoserver",

  // Shown while the galaxy is offline. Leave empty for the default text.
  // E.g. "Next test session: Saturday 14 December, 19:00 UTC."
  offlineMessage: "",

  // How often to check the status while the page is open, in seconds.
  refreshSeconds: 30,
};
