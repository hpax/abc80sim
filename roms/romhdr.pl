#!/usr/bin/perl

use strict;
use integer;
use strict;
use File::Spec;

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

my $pfx  = 'rom_';
my $base = shift(@ARGV);

foreach my $r (@ARGV) {
    next unless (-f $r);
    my @st = stat(_);
    printf "extern const unsigned char %s[%u];\n",
	make_symbol($pfx, $r, $base), $st[7];
}

exit 0;
