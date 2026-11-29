Name:           oxygen-browser
Version:        1.0.0
Release:        1%{?dist}
Summary:        Lightweight, privacy-first web browser built on Mozilla Gecko (ESR 153.8.0)

License:        MPL-2.0
URL:            https://oxygenbrowser.org
BuildArch:      x86_64

Requires:       gtk3 >= 3.24
Requires:       dbus-glib
Requires:       alsa-lib
Requires:       sqlite-libs
Requires:       nss
Requires:       libX11-xcb

%description
Oxygen Browser is an independent, privacy-first desktop browser powered by the
Mozilla Gecko / Quantum / WebRender engine (based on Firefox ESR 153.8.0) with
built-in Oxygen Shields ad/tracker blocking, fingerprint defense, HTTPS-Only
enforcement, and inactive-tab Memory Saver.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}/opt/oxygen-browser
mkdir -p %{buildroot}%{_bindir}
mkdir -p %{buildroot}%{_datadir}/applications
mkdir -p %{buildroot}%{_datadir}/icons/hicolor/256x256/apps

cp -a %{_sourcedir}/oxygen/* %{buildroot}/opt/oxygen-browser/
ln -sf /opt/oxygen-browser/oxygen %{buildroot}%{_bindir}/oxygen-browser
install -m 0644 %{_sourcedir}/oxygen-browser.desktop %{buildroot}%{_datadir}/applications/oxygen-browser.desktop
if [ -f %{_sourcedir}/oxygen-256.png ]; then
    install -m 0644 %{_sourcedir}/oxygen-256.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/oxygen-browser.png
fi

%files
/opt/oxygen-browser
%{_bindir}/oxygen-browser
%{_datadir}/applications/oxygen-browser.desktop
%{_datadir}/icons/hicolor/256x256/apps/oxygen-browser.png

%post
/usr/bin/update-desktop-database &> /dev/null || :
/usr/bin/gtk-update-icon-cache -f -t %{_datadir}/icons/hicolor &> /dev/null || :

%postun
/usr/bin/update-desktop-database &> /dev/null || :
/usr/bin/gtk-update-icon-cache -f -t %{_datadir}/icons/hicolor &> /dev/null || :
