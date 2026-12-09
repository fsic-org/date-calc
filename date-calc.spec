Name: date-calc
Version: 0.3.0
Release: alt1
Summary: Date calculator
License: GPL-3.0-or-later
Group: System/X11

Source: %name-%version.tar

BuildRequires: gcc
BuildRequires: pkgconfig(gtk+-3.0)

%description
Simple GTK3 desktop application to calculate the difference between two dates
and add or subtract years, months, and days.

%prep
%setup

%build
%make_build PREFIX=/usr

%check
make test

%install
%makeinstall_std PREFIX=/usr

%files
%_bindir/date-calc
%_desktopdir/date-calc.desktop
