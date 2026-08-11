# Makefile

prefix = /usr/local
bindir = $(prefix)/bin

all:
	mkdir -p ./bin
	cp scripts/tleupdate bin/
	$(MAKE) -C src

test-alpha5:
	$(CC) -Isrc tests/test_alpha5.c src/satutl.c src/ferror.c -lm -o /tmp/sattools-test-alpha5
	/tmp/sattools-test-alpha5

test-tleinfo-alpha5: test-alpha5
	mkdir -p ./bin
	$(MAKE) -C src tleinfo
	./bin/tleinfo -c tests/alpha5.tle -i A1234 -u | grep -q '^1 A1234'
	./bin/tleinfo -c tests/alpha5.tle -1 -i A1234 | grep -q '^A1234 '
	./bin/tleinfo -c tests/alpha5.tle -1 -a -i A1234 | grep -q '^A1234 '
	./bin/tleinfo -c tests/alpha5.tle -1 -b -i A1234 | grep -q '^A1234 '
	./bin/tleinfo -c tests/alpha5.tle -f -i A1234 | grep -q '^# Satellite ID = A1234$$'
	./bin/tleinfo -c tests/alpha5.tle -1 -i 25544 | grep -q '^25544 '
	! ./bin/tleinfo -c tests/alpha5.tle -i I0000 >/dev/null 2>&1

test-residuals-alpha5: test-alpha5
	mkdir -p ./bin
	$(MAKE) -C src residuals
	ST_DATADIR=tests ./bin/residuals -d tests/residuals-alpha5.dat -c tests/alpha5.tle | grep -q '^A1234 '
	ST_DATADIR=tests ./bin/residuals -d tests/residuals-alpha5.dat -c tests/alpha5.tle | grep -q '^25544 '
	./bin/residuals -i A1234 -h | grep -q 'numeric or Alpha-5'
	! ./bin/residuals -i I0000 -h >/dev/null 2>&1

test-maps-alpha5: test-alpha5
	mkdir -p ./bin
	$(MAKE) -C src skymap satorbit
	env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/skymap -i A1234 -h | grep -q 'numeric or Alpha-5'
	env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/skymap -P A1234 -h >/dev/null
	! env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/skymap -i I0000 -h >/dev/null 2>&1
	env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/satorbit -i A1234 -h | grep -q 'Numeric or Alpha-5'
	env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/satorbit -c tests/alpha5.tle -i A1234 -g /null >/dev/null
	! env -u ST_COSPAR ST_DATADIR=. ST_TLEDIR=tests ./bin/satorbit -i I0000 -h >/dev/null 2>&1

test-faketle-alpha5: test-alpha5
	mkdir -p ./bin
	$(MAKE) -C src faketle
	./bin/faketle -q 500 -Q 500 -I 97 -n 0 -w 0 -m 0 -t 2024-01-01T00:00:00 -i A1234 | grep -q '^1 A1234U'
	./bin/faketle -q 500 -Q 500 -I 97 -n 0 -w 0 -m 0 -t 2024-01-01T00:00:00 -i A1234 | grep -q '^2 A1234 '
	./bin/faketle -q 500 -Q 500 -I 97 -n 0 -w 0 -m 0 -t 2024-01-01T00:00:00 -i A1234 | awk '{ sum=0; for (i=1; i<length($$0); i++) { c=substr($$0,i,1); if (c ~ /[0-9]/) sum+=c; else if (c=="-") sum++ } if (sum%10 != substr($$0,length($$0),1)) exit 1 } END { if (NR!=2) exit 1 }'
	./bin/faketle -q 500 -Q 500 -I 97 -n 0 -w 0 -m 0 -t 2024-01-01T00:00:00 -i 25544 | grep -q '^1 25544U'
	! ./bin/faketle -i I0000 -h >/dev/null 2>&1

test-propagate-pass-alpha5: test-alpha5
	mkdir -p ./bin
	$(MAKE) -C src propagate pass
	ST_TLEDIR=tests ./bin/propagate -c tests/alpha5.tle -i A1234 -t 2024-01-03T00:00:00 | grep -q '^1 A1234U'
	ST_TLEDIR=tests ./bin/propagate -c tests/alpha5.tle -i A1234 -t 2024-01-03T00:00:00 | grep -q '^2 A1234 '
	ST_TLEDIR=tests ./bin/propagate -c tests/alpha5.tle -i A1234 -t 2024-01-03T00:00:00 | awk '{ sum=0; for (i=1; i<length($$0); i++) { c=substr($$0,i,1); if (c ~ /[0-9]/) sum+=c; else if (c=="-") sum++ } if (sum%10 != substr($$0,length($$0),1)) exit 1 } END { if (NR!=2) exit 1 }'
	! ST_TLEDIR=tests ./bin/propagate -i I0000 -h >/dev/null 2>&1
	env -u ST_COSPAR ST_DATADIR=tests ST_TLEDIR=tests ./bin/pass -c tests/alpha5.tle -i A1234 -s 9999 -t 2024-01-02T00:00:00 -l 6h -a -q | grep -q '^A1234 '
	env -u ST_COSPAR ST_DATADIR=tests ST_TLEDIR=tests ./bin/pass -c tests/alpha5.tle -i A1234 -s 9999 -t 2024-01-02T00:00:00 -l 6h -a -q -R -M 0 | grep -q '^A1234 '
	env -u ST_COSPAR ST_DATADIR=tests ST_TLEDIR=tests ./bin/pass -i A1234 -h | grep -q 'numeric or Alpha-5'
	! env -u ST_COSPAR ST_DATADIR=tests ST_TLEDIR=tests ./bin/pass -i I0000 -h >/dev/null 2>&1

clean:
	rm -f *.o
	rm -f *~
	rm -f src/*.o
	rm -f src/*~
	rm -rf bin
