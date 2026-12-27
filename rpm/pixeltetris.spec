Name: pixeltetris
Version: 1.0
Release: 10
Summary: PixelTetris for Sailfish OS
License: MIT and OFL
URL: https://github.com/mvlassis/pixeltetris
BuildRequires: pkgconfig(sdl2)
BuildRequires: pkgconfig(freetype2)
BuildRequires: pkgconfig(libpng)

%description
PixelTetris with touchscreen and controller support.

%prep
%build
make -j4 CXX=%{__cxx} CXXFLAGS="%{optflags} -std=c++17"

%install
install -Dm755 pixel-game %{buildroot}/usr/bin/pixeltetris
install -Dm644 pixeltetris.desktop %{buildroot}/usr/share/applications/pixeltetris.desktop
mkdir -p %{buildroot}/usr/share/pixeltetris
cp -r pixeltetris/assets pixeltetris/LICENSE %{buildroot}/usr/share/pixeltetris/
for s in 86 108 128 172; do
  install -Dm644 icon-$s.png %{buildroot}/usr/share/icons/hicolor/${s}x${s}/apps/pixeltetris.png
done

%files
/usr/bin/pixeltetris
/usr/share/pixeltetris
/usr/share/applications/pixeltetris.desktop
/usr/share/icons/hicolor/*/apps/pixeltetris.png
