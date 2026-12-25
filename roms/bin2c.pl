#!/usr/bin/perl
## -----------------------------------------------------------------------
##
##   Copyright 1998-2013 H. Peter Anvin - All Rights Reserved
##
##   This program is free software; you can redistribute it and/or modify
##   it under the terms of the GNU General Public License as published by
##   the Free Software Foundation, Inc., 53 Temple Place Ste 330,
##   Boston MA 02111-1307, USA; either version 2 of the License, or
##   (at your option) any later version; incorporated herein by reference.
##
## -----------------------------------------------------------------------

#
# bin2c.pl: binary file to C source converter
#

use strict;
use integer;
use bytes;
use File::Spec;

binmode STDIN;

sub make_symbol($$$) {
    my($prefix, $input_file, $basedir) = @_;

    $basedir = File::Spec->curdir() unless (defined($basedir));

    my $p = File::Spec->abs2rel($input_file, $basedir);
    my($v,$d,$f) = File::Spec->splitpath($p);
    $f =~ s/\..*$//;		# Strip extension
    $f = $prefix.$d.'_'.$f;
    $f =~ s/[^A-Za-z0-9]+/_/g;
    return $f;
}

my($input_file, $basedir) = @ARGV;

if (!defined($input_file)) {
    print STDERR "Usage: $0 input_file [basedir] > output_file\n";
    exit 1;
}

my $table_name = make_symbol('rom_', $input_file, $basedir);

open(my $in, '<:raw', $input_file)
    or die "$0: unable to open input file $input_file: $!\n";

my $total_len = 0;
my $data = '';
while ((my $n = read(IN, $data, 65536, $total_len)) > 0) {
    $total_len += $n;
}
close($in);

# Prototype to keep the compiler from complaining
printf "extern const unsigned char %s[%d];\n", $table_name, $total_len;

printf "const unsigned char %s[%d] = {\n", $table_name, $total_len;

my $pos = 0;
my $linelen = 8;

for (my $i = 0; $i < $total_len; $i++) {
    my $byte = substr($data, $i, 1);
    if ($pos >= $linelen) {
	print ",\n\t";
	$pos = 0;
    } elsif ( $pos > 0 ) {
	print ", ";
    } else {
	print "\t";
    }
    printf("0x%02x", unpack("C", $byte));
    $pos++;
}

print "\n};\n";

exit 0;
