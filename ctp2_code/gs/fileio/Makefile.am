#
# $Id$
#

include $(ctp2_code)/os/autoconf/Makefile.common

noinst_LTLIBRARIES = libgsfileio.la

if WIN32
CTP2_WIN32_FREETYPE_INC=\
	-I$(ctp2_code)/ui/freetype
CTP2_WIN32_MILES_INC=\
	-I$(ctp2_code)/libs/miles
CTP2_WIN32_ZLIB_INC=\
	-I$(ctp2_code)/libs/zlib
endif
CTP2_ANET_INC=-I$(ctp2_code)/libs/anet/h

libgsfileio_la_SOURCES = \
	CivPaths.cpp \
	SavePath.cpp \
	../../libs/utf8proc/utf8proc.c \
	DisplayText.cpp \
	Graphemes.cpp \
	Utf8.cpp \
	ArchiveRecord.h \
	ArchiveText.h \
	AssetPath.h \
	ScenarioCalendar.h \
	ScenarioCatalog.h \
	ScenarioDisplay.h \
	TextFormat.h \
	TextResource.h \
	SavePath.h \
	QueueFile.h \
	DisplayText.h \
	Graphemes.h \
	Utf8.h \
	civscenarios.cpp \
	GameFile.cpp \
	prjfile.cpp \
	Token.cpp

libgsfileio_la_LDFLAGS = -static

AM_CFLAGS=\
	-DUTF8PROC_STATIC $(CTP2_CFLAGS)

AM_CXXFLAGS=\
	$(CTP2_CXXFLAGS)

AM_CPPFLAGS=\
	$(CTP2_CPPFLAGS)


EXTRA_DIST = ../../libs/utf8proc/utf8proc.h \
	../../libs/utf8proc/utf8proc_data.c \
	../../libs/utf8proc/LICENSE.md \
	../../libs/utf8proc/README.ctp2
