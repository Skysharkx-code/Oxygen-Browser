// Oxygen Browser Default Preferences (Gecko / Firefox ESR 153.8.0)

pref("startup.homepage_override_url", "about:newtab");
pref("startup.homepage_welcome_url", "about:newtab");
pref("browser.startup.homepage", "about:newtab");
pref("browser.newtabpage.enabled", true);

// Oxygen Telemetry Policy: strictly disabled by default
pref("datareporting.healthreport.uploadEnabled", false);
pref("datareporting.policy.dataSubmissionEnabled", false);
pref("toolkit.telemetry.enabled", false);
pref("toolkit.telemetry.unified", false);
pref("toolkit.telemetry.archive.enabled", false);
pref("app.shield.optoutstudies.enabled", false);
pref("browser.crashReports.unsubmittedCheck.autoSubmit2", false);
pref("browser.ping-centre.telemetry", false);

// Oxygen Privacy & Security Hardening (with Fission Site Isolation intact)
pref("dom.security.https_first", true);
pref("dom.security.https_first_pbm", true);
pref("network.cookie.cookieBehavior", 5);  // Total Cookie Protection (dFPI)
pref("privacy.trackingprotection.enabled", true);
pref("privacy.trackingprotection.socialtracking.enabled", true);
pref("privacy.trackingprotection.cryptomining.enabled", true);
pref("privacy.trackingprotection.fingerprinting.enabled", true);
pref("privacy.globalprivacycontrol.enabled", true);
pref("privacy.globalprivacycontrol.functionality.enabled", true);
pref("fission.autostart", true);

// Oxygen Custom Modules Preferences
pref("oxygen.adblock.enabled", true);
pref("oxygen.adblock.cosmetic.enabled", true);
pref("oxygen.privacy.strip_tracking_params", true);
pref("oxygen.theme.mode", "dark");
pref("oxygen.theme.forcedark.mode", "off");
pref("oxygen.performance.mode", "balanced");
pref("oxygen.update.channel", "stable");

// Default Search Engine
pref("browser.search.defaultenginename", "Google");
pref("browser.urlbar.suggest.searches", true);
pref("browser.urlbar.quicksuggest.enabled", false);
pref("browser.urlbar.sponsoredTopSites", false);
