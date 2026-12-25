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

sub make_symbol($$) {
    my($prefix, $f) = @_;

    $f =~ s/\..*$//;		# Strip extension
    $f = $prefix.$f;
    $f =~ s/[^A-Za-z0-9]+/_/g;
    return $f;
}

my($input_file, $output_file, $header_file, $symbol_base) = @ARGV;

if (!defined($input_file) || !defined($output_file)) {
    print STDERR "Usage: $0 input_file output_file header_file [symbol_basename]\n";
    exit 1;
}
$symbol_base = $input_file unless(defined($symbol_base));

my $table_name = make_symbol('rom_', $symbol_base);

open(my $in, '<:raw', $input_file)
    or die "$0: unable to open input file $input_file: $!\n";

my $total_len = 0;
my $data = '';
while ((my $n = read($in, $data, 65536, $total_len)) > 0) {
    $total_len += $n;
}
close($in);


# Prototype to keep the compiler from complainingi
my $proto = sprintf("extern const unsigned char %s[%d];\n",
		    $table_name, $total_len);

if (defined($header_file)) {
    open(my $hdr, '>', $header_file) or die "$0: $header_file: $!\n";
    print $hdr $proto;
    close($hdr);
}

open(my $out, '>', $output_file) or die "$0: $output_file: $!\n";

print $out $proto;
printf $out "const unsigned char %s[%d] = {\n", $table_name, $total_len;

my $pos = 0;
my $linelen = 8;

for (my $i = 0; $i < $total_len; $i++) {
    my $byte = substr($data, $i, 1);
    if ($pos >= $linelen) {
	print $out ",\n\t";
	$pos = 0;
    } elsif ( $pos > 0 ) {
	print $out ", ";
    } else {
	print $out "\t";
    }
    printf $out '0x%02x', unpack("C", $byte);
    $pos++;
}

print $out "\n};\n";
close($out);

exit 0;
