#------------------------------------------------------------------------------
#
#  Copyright (C) 2006-2024  Florian Pose, Ingenieurgemeinschaft IgH
#
#  This file is part of the IgH EtherCAT master userspace library.
#
#  The IgH EtherCAT master userspace library is free software; you can
#  redistribute it and/or modify it under the terms of the GNU Lesser General
#  Public License as published by the Free Software Foundation; version 2.1 of
#  the License.
#
#  The IgH EtherCAT master userspace library is distributed in the hope that
#  it will be useful, but WITHOUT ANY WARRANTY; without even the implied
#  warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU Lesser General Public License for more details.
#
#  You should have received a copy of the GNU Lesser General Public License
#  along with the IgH EtherCAT master userspace library. If not, see
#  <http://www.gnu.org/licenses/>.
#
#------------------------------------------------------------------------------

lib_LTLIBRARIES = libfakeethercat.la

#------------------------------------------------------------------------------

libfakeethercat_la_SOURCES = \
	fakeethercat.cpp

noinst_HEADERS = \
	fakeethercat.h

EXTRA_DIST = \
	README.md

libfakeethercat_la_CXXFLAGS = \
	-std=c++11 \
	-fno-strict-aliasing \
	-Wall \
	-I$(top_srcdir)/include \
	-Dethercat_EXPORTS \
	-fvisibility=hidden \
	$(RTIPC_CFLAGS)

libfakeethercat_la_LDFLAGS = -version-info $(LIBETHERCAT_VERSION_INFO) \
	$(RTIPC_LIBS) \
	-Wl,--version-script=$(srcdir)/../lib/libethercat.map \
	-fvisibility=hidden

libfakeethercat_la_DEPENDENCIES = ../lib/libethercat.map

# Package metadata ELF note for SBOM tools, regenerated on every make, but
# only rewritten (and the library relinked) when the git commit changes.

if ENABLE_PACKAGE_METADATA
nodist_libfakeethercat_la_SOURCES = package-note.c
BUILT_SOURCES = package-note.c
CLEANFILES = package-note.c
endif

package-note.c: FORCE
	$(AM_V_GEN)$(SHELL) $(top_srcdir)/script/package-note.sh $@ \
		libfakeethercat $(VERSION) LGPL-2.1-only $(top_srcdir)

FORCE:

.PHONY: FORCE

# Public API regression tests; no EtherCAT devices or activation required.
check_PROGRAMS = pdo_position_test
TESTS = $(check_PROGRAMS)

pdo_position_test_SOURCES = pdo_position_test.cpp
pdo_position_test_CPPFLAGS = -I$(top_srcdir)/include
pdo_position_test_CXXFLAGS = -std=c++11 -Wall -Wextra
pdo_position_test_LDADD = libfakeethercat.la
