# perl tools/wild/make.pl : lines.txt to core/wild_text.h (C) and tools/recomp/wild_text.cs (C#). Reads the owner's ROMs only to find
# where each message ends. wildText: for each entry 3 bytes place of the message's end, 2 bytes length, 1 byte its Special items (top bit: only looked at), 1 byte its picture (+ 16 only before the missiles of game 1, + 32 only after), then the new pages in the game's
# letters. The top three bits of the length: 0, or the number of an entry that is shown once each time the app runs. A thing to find
# has its square in place of the place in the ROM, F00000 + y * 256 + x, and its pages end like a message. Game 1's entries come first; wildTwo is where game 2's begin. An entry with place 0 ends each list.
use strict; my %rom; for my $g (1,2){ local $/; open my $f,"<:raw","build/lab2/$g.sfc" or die; $rom{$g}=<$f>; }
my $open=0; sub enc { my($g,$s)=@_; my $o="";
  for my $c (split //,$s){ my $n=ord $c; my $v;
    if($c=~/[0-9]/){$v=$n-47} elsif($c=~/[A-Z]/){$v=$n-54} elsif($c=~/[a-z]/){$v=$n-60} elsif($c eq ","){$v=63}
    elsif($g==1){ my %m=(" "=>0xCF,"."=>0x9B,"!"=>0x94,"?"=>0x95,":"=>0x9A,"'"=>0x99,"-"=>0x5A,'"'=>0x40); $v=$m{$c} }
    else { my %m=(" "=>0,"."=>0x40,"!"=>0x41,"?"=>0x42,":"=>0x43,"'"=>0x45,"-"=>0x49); $v=$m{$c}; if($c eq '"'){ $v=$open?0x47:0x48; $open=!$open } }
    die "no letter '$c' in game $g: $s\n" if !defined $v; $o.=chr $v }
  return $o }
sub plain { my($g,$s)=@_; my $o=""; for my $v (unpack "C*",$s){ $o.= $v>=1&&$v<=10?chr($v+47):$v>=11&&$v<=36?chr($v+54):$v>=37&&$v<=62?chr($v+60):$v==63?",":$g==1?($v==0xCF?" ":$v==0x9B?".":$v==0x94?"!":$v==0x95?"?":$v==0x99?"'":$v==0xF9?"/":"~"):($v==0?" ":$v==0x40?".":$v==0x41?"!":$v==0x42?"?":$v==0x45?"'":"~") } $o }
my @names=map{chomp;$_}do{ open my $l,'<','tools/wild/art/order.txt' or die; <$l> }; my %pic; for(@names){ my($g,$n,$w)=split; $pic{$n}=[$g,$w] }
sub words { my $w=shift; my %o=(show=>0,once=>0,shop=>0,mask=>0,ask=>0); $o{once}=1 if $w=~/ once/; if($w=~/ show (\w+)/){ die "no picture $1\n" if !$pic{$1}; $o{show}=$pic{$1}[1] } $o{show}|=16 if $w=~/ before/; $o{show}|=32 if $w=~/ after/; $o{shop}=1 if $w=~/ shop/; $o{ask}=1 if $w=~/ ask/; $o{mask}=$1 if $w=~/ gives (\d+)/; $o{mask}=$1|128 if $w=~/ until (\d+)/; %o }
my(@e,$cur); open my $f,"<","tools/wild/lines.txt" or die;
while(<$f>){ s/[\r\n]+$//; next if /^#/;
  if(/^\@([12]) find ([0-9A-F]{2}),([0-9A-F]{2})(.*?) \| (.*)/){ $cur={g=>$1,x=>hex $2,y=>hex $3,find=>1,words($4),at=>"$2,$3",what=>$5,p=>[[]]}; push @e,$cur }
  elsif(/^\@([12]) part ([0-9]+)(.*?) \| (.*)/){ $cur={g=>$1,x=>$2+0,y=>0x80,part=>1,find=>1,words($3),at=>"part $2",what=>$4,p=>[[]]}; push @e,$cur }
  elsif(/^\@([12]) ([0-9A-F]{6}) (.*?)((?: once| shop| gives \d+)*) \| (.*)/){ $cur={g=>$1,at=>$2,end=>$3,words($4),what=>$5,p=>[[]]}; push @e,$cur }
  elsif($_ eq "-"){ push @{$cur->{p}},[] } else { push @{$cur->{p}[-1]},$_ } }
my %once; my %out=(1=>"",2=>""); my %n;
for my $e (@e){ my $g=$e->{g}; my $once=$e->{once}?++$once{$g}:0; die "too many once" if $once>7; my $a=$e->{find}?0:hex $e->{at}; my $o=$g==1?$a:(($a>>16)&0x7f)<<15|$a&0x7fff;
  if($e->{find}&&!$e->{part}){ my $b=$g==1?0x20000:0x2BDE5; die "$e->{at}: that square is taken\n" if ord(substr($rom{$g},$b+$e->{y}*256+$e->{x}*2+1,1))&63 }
  my $noKey=$g==1&&$e->{at} eq "19752C";                       # this one ends without waiting for a button
  my $key=$g==1?"\xFC\xFF":"\xFF\x01\xFF\x00"; my $end;
  if($e->{find}){ $end=0xF00000+$e->{y}*256+$e->{x} } elsif($noKey){ my $k=enc(1,"late!"); $end=index($rom{1},$k,$o)+length $k }
  else { $end=index($rom{$g},$key,$o); die "no end $e->{at}" if $end<0||$end-$o>700; $end+=$g==1?1:2 }
  if(!$e->{find}){ (my $want=$e->{end})=~s{/}{ }g; my $have=plain($g,substr($rom{$g},$end-60,60)); $have=~s{/}{ }g; $have=~s/~+(\x03|\/)?/ /g; (my $h=$have)=~s/[^A-Za-z.!?']//g; (my $w=$want)=~s/[^A-Za-z.!?']//g;
  die "$e->{at}: ends '$have', not '$want'\n" if $want ne "*" && index($h,$w)<0; print "$e->{at} ends: ",substr($have,-34),"\n" if $want eq "*"; }
  my @t; for my $p (@{$e->{p}}){ my($ml,$mw)=$g==1?(5,23):$e->{shop}?(1,24):(3,24); $open=0; die "$e->{at}: ".@$p." lines\n" if @$p>$ml||!@$p; for(@$p){ die "$e->{at}: too wide (".length($_)."): $_\n" if length($_)>$mw } push @t,join($g==1?"\xF9":"\xFF\x03",map{enc($g,$_)}@$p) }
  my $s=$g==1?"\xFA".join("\xFC\xFA",@t)."\xFC":join("\xFF\x01",@t)."\xFF\x01"; $s="\xFC".substr($s,0,-1) if $noKey;
  if($e->{find}){ $s=$g==1?join("\xFC\xFA",@t).($e->{ask}?"\xF9\xF8\x01\xFF":"\xFC\xFF"):join("\xFF\x01",@t)."\xFF\x01\xFF\x00" }
  $out{$g}.=pack("CCCvCC",$end&255,$end>>8&255,$end>>16,length($s)|$once<<13,$e->{mask},$e->{show}||0).$s."\xFF"; $n{$g}++ }
my $all=$out{1}."\0\0\0"; my $two=length $all; $all.=$out{2}."\0\0\0";
my $hex=join ",",map{sprintf "0x%02X",$_} unpack "C*",$all; my $note="// Made by tools/wild/make.pl from tools/wild/lines.txt\n";
open my $h,">","core/wild_text.h"; print $h "${note}static const u8 wildText[] = { $hex };\nenum { wildTwo = $two };\n";
open my $c,">","tools/recomp/wild_text.cs"; print $c "${note}    static readonly u8[] wildText = { $hex };\n    const int wildTwo = $two;\n";
print "game 1: $n{1} entries, ".length($out{1})." bytes; game 2: $n{2}, ".length($out{2})."\n";
