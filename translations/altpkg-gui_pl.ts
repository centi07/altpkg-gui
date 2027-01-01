<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="pl" sourcelanguage="en">
<context>
    <name>Altpkg</name>
    <message>
        <location filename="../src/altpkg.cpp" line="41"/>
        <source>%1
%2 needs: %3</source>
        <translation>%1
%2 potrzebuje: %3</translation>
    </message>
    <message>
        <location filename="../src/altpkg.cpp" line="45"/>
        <source>Another file says the opposite:

%1

Portage reads it after the file of altpkg, so these flags would do nothing. Change or remove them there first. Nothing was changed.</source>
        <translation>Inny plik mówi coś przeciwnego:

%1

Portage czyta go po pliku altpkg, więc te flagi nic by nie dały. Najpierw zmień je albo usuń w tamtym pliku. Nic nie zostało zmienione.</translation>
    </message>
    <message>
        <location filename="../src/altpkg.cpp" line="57"/>
        <source>Cannot run &apos;%1&apos;. Is altpkg installed?</source>
        <translation>Nie można uruchomić „%1”. Czy altpkg jest zainstalowany?</translation>
    </message>
    <message>
        <location filename="../src/altpkg.cpp" line="77"/>
        <source>This version of altpkg is too old. Please update it.</source>
        <translation>Ta wersja altpkg jest za stara. Zaktualizuj ją.</translation>
    </message>
    <message>
        <location filename="../src/altpkg.cpp" line="81"/>
        <source>Cannot read the output of altpkg.</source>
        <translation>Nie można odczytać wyniku altpkg.</translation>
    </message>
</context>
<context>
    <name>CleaningPage</name>
    <message>
        <location filename="../src/cleaningpage.cpp" line="17"/>
        <source>&amp;Clean files…</source>
        <translation>Wyczyść &amp;pliki…</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="17"/>
        <source>&amp;Remove unneeded packages…</source>
        <translation>&amp;Usuń zbędne pakiety…</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="50"/>
        <source>Downloaded files</source>
        <translation>Pobrane pliki</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="51"/>
        <source>Deletes downloaded packages and sources that are no longer needed, and files left over from building. Shows a list and asks before deleting.</source>
        <translation>Usuwa pobrane paczki i źródła, które nie są już potrzebne, oraz pozostałości po kompilacji. Przed usunięciem pokazuje listę i pyta o zgodę.</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="54"/>
        <source>Unneeded packages</source>
        <translation>Zbędne pakiety</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="55"/>
        <source>Removes packages that were installed as dependencies and that nothing needs any more. Check the list before you agree.</source>
        <translation>Usuwa pakiety zainstalowane jako zależności, których nic już nie potrzebuje. Przejrzyj listę, zanim się zgodzisz.</translation>
    </message>
    <message>
        <location filename="../src/cleaningpage.cpp" line="86"/>
        <source>Also old &amp;kernels (kept: the running one and this many of the newest: %1)</source>
        <translation>Także stare &amp;jądra (zostaje działające i tyle najnowszych: %1)</translation>
    </message>
</context>
<context>
    <name>DetailsPane</name>
    <message>
        <location filename="../src/detailspane.cpp" line="39"/>
        <source>Select a package to see its details.</source>
        <translation>Wybierz pakiet, aby zobaczyć szczegóły.</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="59"/>
        <source>Installed:</source>
        <translation>Zainstalowana:</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="60"/>
        <source>Available:</source>
        <translation>Dostępna:</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="61"/>
        <source>Held back by:</source>
        <translation>Wstrzymuje:</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="62"/>
        <source>These packages need the installed version</source>
        <translation>Te pakiety wymagają zainstalowanej wersji</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="63"/>
        <source>Repository:</source>
        <translation>Repozytorium:</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="64"/>
        <source>Homepage:</source>
        <translation>Strona domowa:</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="69"/>
        <location filename="../src/detailspane.cpp" line="221"/>
        <source>I&amp;nstall</source>
        <translation>Zai&amp;nstaluj</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="72"/>
        <source>U&amp;pdate</source>
        <translation>Ak&amp;tualizuj</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="75"/>
        <source>Updates only this package and what it needs</source>
        <translation>Aktualizuje tylko ten pakiet i to, czego potrzebuje</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="76"/>
        <source>&amp;Remove</source>
        <translation>&amp;Usuń</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="78"/>
        <source>&amp;More…</source>
        <translation>&amp;Więcej…</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="80"/>
        <source>Shows its USE flags to change them, its files, which packages need it, and its history</source>
        <translation>Pokazuje flagi USE pakietu i pozwala je zmienić, a także jego pliki, pakiety, które go potrzebują, i historię</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="165"/>
        <source>no</source>
        <translation>nie</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="167"/>
        <source>%1 (testing branch)</source>
        <translation>%1 (gałąź testowa)</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="171"/>
        <source>Portage may still build it, for example if your USE flags are different.</source>
        <translation>Portage może ją mimo to skompilować, np. gdy masz inne flagi USE.</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="174"/>
        <source>unknown</source>
        <translation>nie wiadomo</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="189"/>
        <source>&amp;Copy name</source>
        <translation>&amp;Kopiuj nazwę</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="219"/>
        <source>Checking what it needs…</source>
        <translation>Sprawdzanie, czego potrzebuje…</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="220"/>
        <source>I&amp;nstall testing version…</source>
        <translation>Zai&amp;nstaluj wersję testową…</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="222"/>
        <source>Shows first what has to be changed for it</source>
        <translation>Najpierw pokazuje, co trzeba dla niego zmienić</translation>
    </message>
    <message>
        <location filename="../src/detailspane.cpp" line="224"/>
        <source>No version can be installed now. On Gentoo it may be masked.</source>
        <translation>Teraz nie można zainstalować żadnej wersji. Na Gentoo pakiet może być zamaskowany.</translation>
    </message>
</context>
<context>
    <name>FlagsPage</name>
    <message>
        <location filename="../src/flagspage.cpp" line="24"/>
        <source>Back to &amp;default</source>
        <translation>Przywróć &amp;domyślną</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="24"/>
        <source>Dis&amp;card</source>
        <translation>&amp;Odrzuć</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="25"/>
        <source>&amp;Save…</source>
        <translation>&amp;Zapisz…</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="26"/>
        <source>Save and &amp;rebuild…</source>
        <translation>Zapisz i &amp;przebuduj…</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="30"/>
        <source>Filter USE flags…</source>
        <translation>Filtruj flagi USE…</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="32"/>
        <source>USE flag</source>
        <translation>Flaga USE</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="32"/>
        <source>State</source>
        <translation>Stan</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="32"/>
        <source>Description</source>
        <translation>Opis</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="39"/>
        <source>Removes the selected flag of this package from package.use</source>
        <translation>Usuwa zaznaczoną flagę tego pakietu z package.use</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="41"/>
        <source>Discards changes that are not saved</source>
        <translation>Odrzuca niezapisane zmiany</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="43"/>
        <source>Writes package.use. An installed package only changes when it is built again.</source>
        <translation>Zapisuje package.use. Zainstalowany pakiet zmieni się dopiero po przebudowaniu.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="45"/>
        <source>Writes package.use and installs the package again with the new flags</source>
        <translation>Zapisuje package.use i instaluje pakiet ponownie z nowymi flagami</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="75"/>
        <source>Not saved: %1</source>
        <translation>Nie zapisano: %1</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="75"/>
        <source>Not saved</source>
        <translation>Nie zapisano</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="112"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="159"/>
        <source>will be turned on</source>
        <translation>zostanie włączona</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="159"/>
        <source>will be turned off</source>
        <translation>zostanie wyłączona</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="159"/>
        <source>will be the default</source>
        <translation>wróci do domyślnej</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="161"/>
        <source>fixed by the profile</source>
        <translation>ustalona przez profil</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="163"/>
        <source>after a rebuild</source>
        <translation>po przebudowaniu</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="165"/>
        <source>set by you</source>
        <translation>ustawiona przez ciebie</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="214"/>
        <source>This package has no USE flags.</source>
        <translation>Ten pakiet nie ma flag USE.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="215"/>
        <source>USE flags: %1</source>
        <translation>Flagi USE: %1</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="216"/>
        <source>USE flags: %1 · changes that are not saved: %2</source>
        <translation>Flagi USE: %1 · niezapisane zmiany: %2</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="253"/>
        <source>Not saved: this needs polkit</source>
        <translation>Nie zapisano: potrzebny jest polkit</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="256"/>
        <source>Asking emerge whether this works…</source>
        <translation>Sprawdzanie w emerge, czy to zadziała…</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="269"/>
        <source>Rebuild with other USE flags</source>
        <translation>Przebudowa z innymi flagami USE</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="282"/>
        <source>The package does not allow this combination of flags. It needs:

%1</source>
        <translation>Pakiet nie pozwala na takie połączenie flag. Wymaga:

%1</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="287"/>
        <source>Other packages need other flags for this:

%1</source>
        <translation>Inne pakiety potrzebują do tego innych flag:

%1</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="288"/>
        <source>The details are in the messages of emerge.</source>
        <translation>Szczegóły są w komunikatach emerge.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="298"/>
        <location filename="../src/flagspage.cpp" line="316"/>
        <source>USE flags</source>
        <translation>Flagi USE</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="298"/>
        <source>emerge cannot install %1 with these flags.</source>
        <translation>emerge nie może zainstalować %1 z tymi flagami.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="303"/>
        <source>If you save them anyway, altpkg looks for what other packages need.</source>
        <translation>Jeśli mimo to je zapiszesz, altpkg sprawdzi, czego potrzebują inne pakiety.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="304"/>
        <source>If you save them anyway, updates of the system may fail until this is solved.</source>
        <translation>Jeśli mimo to je zapiszesz, aktualizacje systemu mogą się nie udawać, dopóki tego nie rozwiążesz.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="307"/>
        <source>Save anyway</source>
        <translation>Zapisz mimo to</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="316"/>
        <source>These flags of %1 cannot be saved.</source>
        <translation>Nie można zapisać tych flag pakietu %1.</translation>
    </message>
    <message>
        <location filename="../src/flagspage.cpp" line="331"/>
        <source>Saving…</source>
        <translation>Zapisywanie…</translation>
    </message>
</context>
<context>
    <name>HistoryPage</name>
    <message>
        <location filename="../src/historypage.cpp" line="40"/>
        <source>installed</source>
        <translation>zainstalowano</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="41"/>
        <source>updated</source>
        <translation>zaktualizowano</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="42"/>
        <source>downgraded</source>
        <translation>cofnięto wersję</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="43"/>
        <source>installed again</source>
        <translation>zainstalowano ponownie</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="44"/>
        <source>removed</source>
        <translation>usunięto</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="50"/>
        <source>%1 h %2 min</source>
        <translation>%1 godz. %2 min</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="51"/>
        <source>%1 min %2 s</source>
        <translation>%1 min %2 s</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="52"/>
        <source>%1 s</source>
        <translation>%1 s</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="60"/>
        <source>Filter by package…</source>
        <translation>Filtruj po nazwie pakietu…</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Date</source>
        <translation>Data</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Package</source>
        <translation>Pakiet</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Action</source>
        <translation>Operacja</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Version</source>
        <translation>Wersja</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Origin</source>
        <translation>Pochodzenie</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="62"/>
        <source>Time</source>
        <translation>Czas</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="66"/>
        <source>If several packages are built at once, their times overlap</source>
        <translation>Jeśli kilka pakietów kompiluje się naraz, ich czasy się nakładają</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="88"/>
        <source>Cannot read the history: %1</source>
        <translation>Nie można odczytać historii: %1</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="110"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="167"/>
        <source>Nothing was installed yet.</source>
        <translation>Nic jeszcze nie zainstalowano.</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="167"/>
        <source>Never installed, as far as the log goes.</source>
        <translation>Według dziennika nigdy nie był instalowany.</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="168"/>
        <source>Entries: %1</source>
        <translation>Wpisy: %1</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="169"/>
        <source>Entries: %1 of %2</source>
        <translation>Wpisy: %1 z %2</translation>
    </message>
    <message>
        <location filename="../src/historypage.cpp" line="170"/>
        <source>compiled: %1, on average in %2</source>
        <translation>kompilacje: %1, średnio %2</translation>
    </message>
</context>
<context>
    <name>LogView</name>
    <message>
        <location filename="../src/logview.cpp" line="28"/>
        <source>Only &amp;warnings and errors</source>
        <translation>Tylko &amp;ostrzeżenia i błędy</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="30"/>
        <source>&amp;Copy text</source>
        <translation>&amp;Kopiuj tekst</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="33"/>
        <source>Filter…</source>
        <translation>Filtruj…</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="35"/>
        <source>Date</source>
        <translation>Data</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="35"/>
        <source>Name</source>
        <translation>Nazwa</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="35"/>
        <source>State</source>
        <translation>Stan</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="126"/>
        <source>Entries: %1</source>
        <translation>Wpisy: %1</translation>
    </message>
    <message>
        <location filename="../src/logview.cpp" line="127"/>
        <source>Entries: %1 of %2</source>
        <translation>Wpisy: %1 z %2</translation>
    </message>
</context>
<context>
    <name>LogsPage</name>
    <message>
        <location filename="../src/logspage.cpp" line="23"/>
        <source>&amp;Commands</source>
        <translation>&amp;Komendy</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="24"/>
        <source>&amp;Messages of packages</source>
        <translation>Ko&amp;munikaty pakietów</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="25"/>
        <source>&amp;Failed builds</source>
        <translation>&amp;Nieudane kompilacje</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="26"/>
        <source>What the last commands printed in the terminal window</source>
        <translation>Co ostatnie komendy wypisały w oknie terminala</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="27"/>
        <source>Warnings and hints that packages gave when they were installed</source>
        <translation>Ostrzeżenia i wskazówki, które pakiety podały przy instalacji</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="28"/>
        <source>They stay until the build files are cleaned or the package is built again</source>
        <translation>Zostają do wyczyszczenia plików kompilacji albo ponownego zbudowania pakietu</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="59"/>
        <location filename="../src/logspage.cpp" line="63"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="81"/>
        <source>finished</source>
        <translation>zakończona</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="81"/>
        <source>interrupted</source>
        <translation>przerwana</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="81"/>
        <source>failed (%1)</source>
        <translation>nieudana (%1)</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="85"/>
        <source>No commands yet.</source>
        <translation>Nie było jeszcze żadnych komend.</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="99"/>
        <source>Error</source>
        <translation>Błąd</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="100"/>
        <source>Warning</source>
        <translation>Ostrzeżenie</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="101"/>
        <source>For developers</source>
        <translation>Dla programistów</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="102"/>
        <source>Hint</source>
        <translation>Wskazówka</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="108"/>
        <source>error</source>
        <translation>błąd</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="109"/>
        <source>warning</source>
        <translation>ostrzeżenie</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="113"/>
        <source>No messages.</source>
        <translation>Brak komunikatów.</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="126"/>
        <source>Cannot read the logs: %1</source>
        <translation>Nie można odczytać dzienników: %1</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="135"/>
        <source>failed</source>
        <translation>nieudana</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="135"/>
        <source>not finished</source>
        <translation>niedokończona</translation>
    </message>
    <message>
        <location filename="../src/logspage.cpp" line="138"/>
        <source>No failed builds.</source>
        <translation>Brak nieudanych kompilacji.</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../src/mainwindow.cpp" line="50"/>
        <source>&amp;Installed</source>
        <translation>Za&amp;instalowane</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="51"/>
        <source>&amp;Search</source>
        <translation>&amp;Szukaj</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="55"/>
        <source>C&amp;leaning</source>
        <translation>&amp;Czyszczenie</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="257"/>
        <source>&amp;Updates</source>
        <translation>&amp;Aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="311"/>
        <source>Looks for updates in the package lists you already have, without downloading anything</source>
        <translation>Szuka aktualizacji w pobranych już listach pakietów, niczego nie pobiera</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="317"/>
        <source>S&amp;ynchronize repositories</source>
        <translation>S&amp;ynchronizuj repozytoria</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="318"/>
        <source>Downloads the current package lists (altpkg update), then checks for updates</source>
        <translation>Pobiera aktualne listy pakietów (altpkg update), a potem sprawdza aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="269"/>
        <source>Updates only the checked packages and what they need</source>
        <translation>Aktualizuje tylko zaznaczone pakiety i to, czego potrzebują</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="53"/>
        <source>&amp;Testing</source>
        <translation>&amp;Testowe</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="54"/>
        <source>USE &amp;flags</source>
        <translation>&amp;Flagi USE</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="58"/>
        <source>Overlays</source>
        <translation>Overlaye</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="59"/>
        <source>Security</source>
        <translation>Bezpieczeństwo</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="60"/>
        <source>News of Gentoo</source>
        <translation>Newsy Gentoo</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="61"/>
        <source>History</source>
        <translation>Historia</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="62"/>
        <source>Logs</source>
        <translation>Dzienniki</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="64"/>
        <source>Settings</source>
        <translation>Ustawienia</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="277"/>
        <source>Update &amp;all</source>
        <translation>Zaktualizuj &amp;wszystko</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="280"/>
        <source>Updates all packages (altpkg upgrade)</source>
        <translation>Aktualizuje wszystkie pakiety (altpkg upgrade)</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="310"/>
        <source>&amp;Check for updates</source>
        <translation>&amp;Sprawdź aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="322"/>
        <source>&amp;Overlays…</source>
        <translation>&amp;Overlaye…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="330"/>
        <source>&amp;News of Gentoo…</source>
        <translation>&amp;Newsy Gentoo…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="334"/>
        <source>S&amp;ecurity…</source>
        <translation>&amp;Bezpieczeństwo…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="335"/>
        <source>Shows installed packages with known security problems</source>
        <translation>Pokazuje zainstalowane pakiety ze znanymi lukami bezpieczeństwa</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="341"/>
        <source>&amp;History…</source>
        <translation>&amp;Historia…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="342"/>
        <source>Shows what was installed and removed, and how long it took</source>
        <translation>Pokazuje, co zainstalowano i usunięto oraz ile to trwało</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="349"/>
        <source>&amp;Logs…</source>
        <translation>&amp;Dzienniki…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="350"/>
        <source>Shows what the last commands printed, and messages and errors of packages</source>
        <translation>Pokazuje, co wypisały ostatnie komendy, oraz komunikaty i błędy pakietów</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="352"/>
        <source>&amp;Settings…</source>
        <translation>&amp;Ustawienia…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="355"/>
        <source>&amp;Menu</source>
        <translation>&amp;Menu</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="412"/>
        <source>&amp;Read…</source>
        <translation>&amp;Czytaj…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="415"/>
        <source>Unread news of Gentoo: %1</source>
        <translation>Nieprzeczytane newsy Gentoo: %1</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="423"/>
        <source>S&amp;how…</source>
        <translation>Po&amp;każ…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="426"/>
        <source>Installed packages with known security problems: %1</source>
        <translation>Zainstalowane pakiety ze znanymi lukami bezpieczeństwa: %1</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="460"/>
        <source>Re&amp;view…</source>
        <translation>Prze&amp;jrzyj…</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="461"/>
        <source>Shows the changes and asks what to do with them (altpkg config)</source>
        <translation>Pokazuje zmiany i pyta, co z nimi zrobić (altpkg config)</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="468"/>
        <source>Configuration files with a new version to review: %1</source>
        <translation>Pliki konfiguracyjne z nową wersją do przejrzenia: %1</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="620"/>
        <source>Update &amp;checked (%1)</source>
        <translation>Zaktualizuj za&amp;znaczone (%1)</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="620"/>
        <source>Update &amp;checked</source>
        <translation>Zaktualizuj za&amp;znaczone</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="675"/>
        <source>Remove package</source>
        <translation>Usuwanie pakietu</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="675"/>
        <source>Remove %1?</source>
        <translation>Usunąć %1?</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="679"/>
        <source>Remove</source>
        <translation>Usuń</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="699"/>
        <source>Operation in progress</source>
        <translation>Operacja w toku</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="700"/>
        <source>The package manager is still running. Closing the window interrupts it.</source>
        <translation>Menedżer pakietów jeszcze działa. Zamknięcie okna go przerwie.</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="702"/>
        <source>Close anyway</source>
        <translation>Zamknij mimo to</translation>
    </message>
    <message>
        <location filename="../src/mainwindow.cpp" line="703"/>
        <source>Keep running</source>
        <translation>Nie przerywaj</translation>
    </message>
</context>
<context>
    <name>NewsPage</name>
    <message>
        <location filename="../src/newspage.cpp" line="39"/>
        <source>&amp;Mark as read</source>
        <translation>&amp;Oznacz jako przeczytane</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="40"/>
        <source>Mark &amp;all as read</source>
        <translation>Oznacz &amp;wszystkie jako przeczytane</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="43"/>
        <source>Date</source>
        <translation>Data</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="43"/>
        <source>Title</source>
        <translation>Tytuł</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="82"/>
        <source>Not marked: %1</source>
        <translation>Nie oznaczono: %1</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="90"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="142"/>
        <source>No news.</source>
        <translation>Brak newsów.</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="142"/>
        <source>Unread: %1 of %2</source>
        <translation>Nieprzeczytane: %1 z %2</translation>
    </message>
    <message>
        <location filename="../src/newspage.cpp" line="180"/>
        <source>Marking…</source>
        <translation>Oznaczanie…</translation>
    </message>
</context>
<context>
    <name>OverlayPage</name>
    <message>
        <location filename="../src/overlaypage.cpp" line="32"/>
        <source>Only &amp;enabled</source>
        <translation>Tylko włą&amp;czone</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="37"/>
        <source>Filter overlays…</source>
        <translation>Filtruj overlaye…</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="39"/>
        <source>Name</source>
        <translation>Nazwa</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="39"/>
        <source>Enabled</source>
        <translation>Włączony</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="39"/>
        <source>Homepage</source>
        <translation>Strona domowa</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="72"/>
        <source>E&amp;nable</source>
        <translation>&amp;Włącz</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="74"/>
        <source>&amp;Disable</source>
        <translation>Wy&amp;łącz</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="75"/>
        <source>Keeps the files of the overlay</source>
        <translation>Zostawia pliki overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="76"/>
        <source>&amp;Remove…</source>
        <translation>&amp;Usuń…</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="77"/>
        <source>Also deletes the files of the overlay</source>
        <translation>Usuwa też pliki overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="73"/>
        <source>S&amp;ync</source>
        <translation>S&amp;ynchronizuj</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="39"/>
        <source>Installed</source>
        <translation>Zainstalowane</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="39"/>
        <source>Last sync</source>
        <translation>Ostatnia synchronizacja</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="44"/>
        <source>Installed packages that came from the overlay</source>
        <translation>Zainstalowane pakiety, które pochodzą z tego overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="79"/>
        <source>&amp;Add other…</source>
        <translation>&amp;Dodaj inny…</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="80"/>
        <source>Adds an overlay that is not on the official list</source>
        <translation>Dodaje overlay spoza oficjalnej listy</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="114"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="142"/>
        <source>yes</source>
        <translation>tak</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="171"/>
        <source>Overlays: %1</source>
        <translation>Overlaye: %1</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="196"/>
        <source>Installed from %1: %2</source>
        <translation>Zainstalowane z %1: %2</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="213"/>
        <source>Remove the overlay %1 and delete its files?</source>
        <translation>Usunąć overlay %1 razem z jego plikami?</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="213"/>
        <source>Disable the overlay %1?</source>
        <translation>Wyłączyć overlay %1?</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="217"/>
        <source>and %1 more</source>
        <translation>i jeszcze %1</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="218"/>
        <source>Installed packages that came from it: %1. They stay installed, but get no more updates from it.</source>
        <translation>Zainstalowane pakiety, które z niego pochodzą: %1. Pozostaną zainstalowane, ale nie dostaną już z niego aktualizacji.</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="221"/>
        <source>It is not on the official list. Changes you made in it may be lost.</source>
        <translation>Nie ma go na oficjalnej liście. Możesz stracić zmiany, które w nim zrobiono.</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="222"/>
        <source>Remove overlay</source>
        <translation>Usuwanie overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="222"/>
        <source>Disable overlay</source>
        <translation>Wyłączanie overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="226"/>
        <source>Remove</source>
        <translation>Usuń</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="226"/>
        <source>Disable</source>
        <translation>Wyłącz</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="238"/>
        <source>Add overlay</source>
        <translation>Dodawanie overlaya</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="247"/>
        <source>Packages from an overlay can run any code as root. Add only overlays you trust.</source>
        <translation>Pakiety z overlaya mogą uruchomić dowolny kod jako root. Dodawaj tylko te, którym ufasz.</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="251"/>
        <source>Add</source>
        <translation>Dodaj</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="254"/>
        <source>Name:</source>
        <translation>Nazwa:</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="255"/>
        <source>Type:</source>
        <translation>Typ:</translation>
    </message>
    <message>
        <location filename="../src/overlaypage.cpp" line="256"/>
        <source>Address:</source>
        <translation>Adres:</translation>
    </message>
</context>
<context>
    <name>Package</name>
    <message>
        <location filename="../src/package.cpp" line="37"/>
        <source>Binary</source>
        <translation>Binarny</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="38"/>
        <source>Source</source>
        <translation>Źródła</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="46"/>
        <source>Internet</source>
        <translation>Internet</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="47"/>
        <source>Sound and video</source>
        <translation>Dźwięk i wideo</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="48"/>
        <source>Graphics</source>
        <translation>Grafika</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="49"/>
        <source>Office and text</source>
        <translation>Biuro i tekst</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="50"/>
        <source>Games</source>
        <translation>Gry</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="51"/>
        <source>Programming and editors</source>
        <translation>Programowanie i edytory</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="52"/>
        <source>Science and education</source>
        <translation>Nauka i edukacja</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="53"/>
        <source>Desktop and appearance</source>
        <translation>Pulpit i wygląd</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="54"/>
        <source>System and tools</source>
        <translation>System i narzędzia</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="55"/>
        <source>Network and servers</source>
        <translation>Sieć i serwery</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="56"/>
        <source>Libraries and modules</source>
        <translation>Biblioteki i moduły</translation>
    </message>
    <message>
        <location filename="../src/package.cpp" line="57"/>
        <source>Other</source>
        <translation>Inne</translation>
    </message>
</context>
<context>
    <name>PackageModel</name>
    <message>
        <location filename="../src/packagemodel.cpp" line="153"/>
        <source>This version cannot be installed now</source>
        <translation>Tej wersji nie da się teraz zainstalować</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="154"/>
        <source>Held back by %1</source>
        <translation>Wstrzymuje: %1</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="160"/>
        <source>Check it to remove it</source>
        <translation>Zaznacz, aby usunąć</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="160"/>
        <source>Check it to install it</source>
        <translation>Zaznacz, aby zainstalować</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="185"/>
        <source>Where the installed version came from</source>
        <translation>Skąd pochodzi zainstalowana wersja</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="186"/>
        <source>Where the available version would come from</source>
        <translation>Skąd będzie pochodzić dostępna wersja</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="190"/>
        <source>Name</source>
        <translation>Nazwa</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="191"/>
        <source>Installed</source>
        <translation>Zainstalowana</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="192"/>
        <source>Available</source>
        <translation>Dostępna</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="193"/>
        <source>Origin</source>
        <translation>Pochodzenie</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="194"/>
        <source>Repository</source>
        <translation>Repozytorium</translation>
    </message>
    <message>
        <location filename="../src/packagemodel.cpp" line="195"/>
        <source>Description</source>
        <translation>Opis</translation>
    </message>
</context>
<context>
    <name>PackagePage</name>
    <message>
        <location filename="../src/packagepage.cpp" line="34"/>
        <source>Search for packages…</source>
        <translation>Szukaj pakietów…</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="35"/>
        <source>Filter updates…</source>
        <translation>Filtruj aktualizacje…</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="36"/>
        <source>Filter installed packages…</source>
        <translation>Filtruj zainstalowane pakiety…</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="77"/>
        <source>Show only packages of one category</source>
        <translation>Pokaż tylko pakiety z jednej kategorii</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="78"/>
        <source>All categories</source>
        <translation>Wszystkie kategorie</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="88"/>
        <source>Also in &amp;descriptions</source>
        <translation>Także w &amp;opisach</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="90"/>
        <source>Debian and Arch always search descriptions too</source>
        <translation>Debian i Arch zawsze szukają też w opisach</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="94"/>
        <source>Also &amp;testing</source>
        <translation>Także &amp;testowe</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="96"/>
        <source>Also shows packages that are only in the testing branch of Gentoo. Their version starts with ~.</source>
        <translation>Pokazuje też pakiety, które są tylko w gałęzi testowej Gentoo. Ich wersja zaczyna się od ~.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="210"/>
        <source>Type at least two characters.</source>
        <translation>Wpisz co najmniej dwa znaki.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="211"/>
        <source>Type at least two characters or choose a category.</source>
        <translation>Wpisz co najmniej dwa znaki albo wybierz kategorię.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="243"/>
        <source>Updates have not been checked yet.</source>
        <translation>Aktualizacje nie były jeszcze sprawdzane.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="251"/>
        <location filename="../src/packagepage.cpp" line="262"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="251"/>
        <source>Checking for updates… This can take up to a minute.</source>
        <translation>Sprawdzanie aktualizacji… Może to potrwać do minuty.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="276"/>
        <source>Searching…</source>
        <translation>Szukanie…</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="319"/>
        <source>No updates. Synchronize the repositories to look for newer versions.</source>
        <translation>Brak aktualizacji. Zsynchronizuj repozytoria, żeby poszukać nowszych wersji.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="321"/>
        <source>No packages found.</source>
        <translation>Nie znaleziono pakietów.</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="323"/>
        <source>Packages: %1</source>
        <translation>Pakiety: %1</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="325"/>
        <source>Packages: %1 of %2</source>
        <translation>Pakiety: %1 z %2</translation>
    </message>
    <message>
        <location filename="../src/packagepage.cpp" line="327"/>
        <source>%1 · Held back: %2</source>
        <translation>%1 · Wstrzymane: %2</translation>
    </message>
</context>
<context>
    <name>PackageWindow</name>
    <message>
        <location filename="../src/packagewindow.cpp" line="37"/>
        <source>Filter files…</source>
        <translation>Filtruj pliki…</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="46"/>
        <source>Package</source>
        <translation>Pakiet</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="46"/>
        <source>Version</source>
        <translation>Wersja</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="61"/>
        <source>&amp;USE flags</source>
        <translation>Flagi &amp;USE</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="62"/>
        <source>&amp;Files</source>
        <translation>&amp;Pliki</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="63"/>
        <source>&amp;Needed by</source>
        <translation>&amp;Wymagany przez</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="64"/>
        <source>&amp;History</source>
        <translation>&amp;Historia</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="65"/>
        <source>Installed packages that depend on this one</source>
        <translation>Zainstalowane pakiety, które od niego zależą</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="86"/>
        <source>No installed package needs it.</source>
        <translation>Żaden zainstalowany pakiet go nie wymaga.</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="86"/>
        <source>Packages: %1</source>
        <translation>Pakiety: %1</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="149"/>
        <source>Looking for packages that need it…</source>
        <translation>Szukanie pakietów, które go wymagają…</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="153"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="174"/>
        <source>No files.</source>
        <translation>Brak plików.</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="175"/>
        <source>Files: %1 · %2</source>
        <translation>Pliki: %1 · %2</translation>
    </message>
    <message>
        <location filename="../src/packagewindow.cpp" line="176"/>
        <source>Files: %1 of %2 · %3</source>
        <translation>Pliki: %1 z %2 · %3</translation>
    </message>
</context>
<context>
    <name>PlanDialog</name>
    <message>
        <location filename="../src/plandialog.cpp" line="16"/>
        <source>Update from %1</source>
        <translation>Aktualizacja z %1</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="17"/>
        <source>Older version, instead of %1</source>
        <translation>Starsza wersja zamiast %1</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="18"/>
        <source>Installed again</source>
        <translation>Ponowna instalacja</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="19"/>
        <source>New</source>
        <translation>Nowy</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="26"/>
        <source>Apply the queue</source>
        <translation>Zastosuj kolejkę</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="32"/>
        <source>Package</source>
        <translation>Pakiet</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="32"/>
        <source>Version</source>
        <translation>Wersja</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="32"/>
        <source>Change</source>
        <translation>Zmiana</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="32"/>
        <source>Origin</source>
        <translation>Pochodzenie</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="40"/>
        <source>Binary package</source>
        <translation>Pakiet binarny</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="41"/>
        <source>Built from source</source>
        <translation>Budowany ze źródeł</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="53"/>
        <source>To install: %1</source>
        <translation>Do zainstalowania: %1</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="54"/>
        <source>Dependencies, also to install: %1</source>
        <translation>Zależności, też do zainstalowania: %1</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="55"/>
        <source>To remove: %1</source>
        <translation>Do usunięcia: %1</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="59"/>
        <source>Apply these changes?</source>
        <translation>Wprowadzić te zmiany?</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="64"/>
        <source>Only these packages are removed, not their dependencies. A package that others still need stays.</source>
        <translation>Usunięte zostaną tylko te pakiety, bez ich zależności. Pakiet, którego potrzebują inne, zostanie.</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="69"/>
        <source>Apply</source>
        <translation>Zastosuj</translation>
    </message>
    <message>
        <location filename="../src/plandialog.cpp" line="70"/>
        <source>Cancel</source>
        <translation>Anuluj</translation>
    </message>
</context>
<context>
    <name>QueueBar</name>
    <message>
        <location filename="../src/queuebar.cpp" line="16"/>
        <source>&amp;Cancel</source>
        <translation>Anu&amp;luj</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="17"/>
        <source>&amp;Apply</source>
        <translation>&amp;Zastosuj</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="23"/>
        <source>Shows the packages in the queue</source>
        <translation>Pokazuje pakiety w kolejce</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="30"/>
        <source>Uncheck a package to take it out of the queue</source>
        <translation>Odznacz pakiet, aby wyjąć go z kolejki</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="32"/>
        <source>Empties the queue and changes nothing</source>
        <translation>Opróżnia kolejkę i niczego nie zmienia</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="34"/>
        <source>Installs and removes all packages in the queue, also those of earlier searches</source>
        <translation>Instaluje i usuwa wszystkie pakiety z kolejki, także te z wcześniejszych wyszukiwań</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="71"/>
        <source>Install %1</source>
        <translation>Zainstaluj %1</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="72"/>
        <source>Remove %1</source>
        <translation>Usuń %1</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="91"/>
        <source>To install: %1</source>
        <translation>Do zainstalowania: %1</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="92"/>
        <source>To remove: %1</source>
        <translation>Do usunięcia: %1</translation>
    </message>
    <message>
        <location filename="../src/queuebar.cpp" line="93"/>
        <source>Looking for dependencies…</source>
        <translation>Sprawdzanie zależności…</translation>
    </message>
</context>
<context>
    <name>RootCommand</name>
    <message>
        <location filename="../src/rootcommand.cpp" line="64"/>
        <source>no password was given</source>
        <translation>nie podano hasła</translation>
    </message>
    <message>
        <location filename="../src/rootcommand.cpp" line="65"/>
        <source>no permission</source>
        <translation>brak uprawnień</translation>
    </message>
    <message>
        <location filename="../src/rootcommand.cpp" line="66"/>
        <source>unknown error</source>
        <translation>nieznany błąd</translation>
    </message>
</context>
<context>
    <name>SecurityPage</name>
    <message>
        <location filename="../src/securitypage.cpp" line="31"/>
        <source>high</source>
        <translation>wysokie</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="32"/>
        <source>normal</source>
        <translation>średnie</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="33"/>
        <source>low</source>
        <translation>niskie</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="34"/>
        <source>unknown</source>
        <translation>nieznane</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="40"/>
        <source>&amp;Install fixed versions…</source>
        <translation>&amp;Zainstaluj poprawione wersje…</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="43"/>
        <source>Severity</source>
        <translation>Zagrożenie</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="43"/>
        <source>Problem</source>
        <translation>Problem</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="51"/>
        <source>Installs the newest versions of all packages listed here that have a fix</source>
        <translation>Instaluje najnowsze wersje wszystkich pakietów z tej listy, które mają poprawkę</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="52"/>
        <source>From the security advisories (GLSA) of Gentoo that you have since the last synchronization. Gentoo does not write one for every problem, and not for packages from overlays.</source>
        <translation>Na podstawie ostrzeżeń bezpieczeństwa Gentoo (GLSA) pobranych przy ostatniej synchronizacji. Gentoo nie opisuje w ten sposób każdej luki ani pakietów z overlayów.</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="88"/>
        <source>Checking the installed packages…</source>
        <translation>Sprawdzanie zainstalowanych pakietów…</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="166"/>
        <source>No advisory is about the versions you have installed.</source>
        <translation>Żadne ostrzeżenie nie dotyczy zainstalowanych wersji.</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="167"/>
        <source>Affected packages: %1</source>
        <translation>Pakiety z lukami: %1</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="179"/>
        <source>Severity: %1</source>
        <translation>Zagrożenie: %1</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="183"/>
        <source>%1: no version with a fix can be installed. Consider removing it.</source>
        <translation>%1: nie ma wersji z poprawką, którą można zainstalować. Rozważ usunięcie pakietu.</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="184"/>
        <source>%1: fixed in %2</source>
        <translation>%1: poprawione w %2</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="191"/>
        <source>What it is</source>
        <translation>Na czym polega</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="192"/>
        <source>What can happen</source>
        <translation>Czym grozi</translation>
    </message>
    <message>
        <location filename="../src/securitypage.cpp" line="193"/>
        <source>Without an update</source>
        <translation>Bez aktualizacji</translation>
    </message>
</context>
<context>
    <name>SettingsPage</name>
    <message>
        <location filename="../src/settingspage.cpp" line="20"/>
        <source>&amp;Defaults</source>
        <translation>&amp;Domyślne</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="21"/>
        <source>Re&amp;vert</source>
        <translation>Co&amp;fnij zmiany</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="21"/>
        <source>Sa&amp;ve…</source>
        <translation>Zapi&amp;sz…</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="27"/>
        <source>Fills in the defaults. They are not saved yet.</source>
        <translation>Wpisuje wartości domyślne, ale jeszcze ich nie zapisuje.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="29"/>
        <source>Discards changes that are not saved</source>
        <translation>Odrzuca niezapisane zmiany</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="32"/>
        <source>Writes the files in /etc/altpkg and asks for the password</source>
        <translation>Zapisuje pliki w /etc/altpkg i pyta o hasło</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="111"/>
        <source>This program</source>
        <translation>Ten program</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="112"/>
        <source>Page at the start:</source>
        <translation>Zakładka na start:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="113"/>
        <source>Installed</source>
        <translation>Zainstalowane</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="113"/>
        <source>Search</source>
        <translation>Szukaj</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="113"/>
        <source>Updates</source>
        <translation>Aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="114"/>
        <source>Cleaning</source>
        <translation>Czyszczenie</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="115"/>
        <source>Language:</source>
        <translation>Język:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="116"/>
        <location filename="../src/settingspage.cpp" line="117"/>
        <source>As in the system</source>
        <translation>Jak w systemie</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="117"/>
        <source>Text size in the terminal:</source>
        <translation>Rozmiar tekstu w terminalu:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="118"/>
        <source>Check for updates at the start</source>
        <translation>Sprawdzaj aktualizacje przy starcie</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="119"/>
        <source>Load the lists again when packages change outside of this program</source>
        <translation>Odświeżaj listy, gdy pakiety zmienią się poza programem</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="120"/>
        <source>Show updates that are held back</source>
        <translation>Pokazuj wstrzymane aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="121"/>
        <source>Remind of configuration files to review</source>
        <translation>Przypominaj o plikach konfiguracyjnych do przejrzenia</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="122"/>
        <source>Remind of unread news of Gentoo</source>
        <translation>Przypominaj o nieprzeczytanych newsach Gentoo</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="123"/>
        <source>Warn of installed packages with known security problems</source>
        <translation>Ostrzegaj o zainstalowanych pakietach ze znanymi lukami bezpieczeństwa</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="124"/>
        <source>Stay in the system tray and tell about new updates</source>
        <translation>Działaj w zasobniku systemowym i powiadamiaj o nowych aktualizacjach</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="125"/>
        <source>Starts with the session. Closing the window only hides it then.</source>
        <translation>Uruchamia się razem z sesją. Zamknięcie okna tylko je wtedy ukrywa.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="126"/>
        <source>Hours between two checks in the tray:</source>
        <translation>Co ile godzin sprawdzać w zasobniku:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="127"/>
        <source>Only looks in the package lists you have, and does not download new ones</source>
        <translation>Sprawdza tylko posiadane listy pakietów i nie pobiera nowych</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="128"/>
        <source>Close the terminal window when a command has succeeded</source>
        <translation>Zamykaj okno terminala, gdy operacja się uda</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="130"/>
        <source>Package management, also in the terminal</source>
        <translation>Zarządzanie pakietami, także w terminalu</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="131"/>
        <source>Packages:</source>
        <translation>Pakiety:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="132"/>
        <source>As Portage is set up</source>
        <translation>Tak, jak ustawiono w Portage</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="132"/>
        <source>Prefer binary packages</source>
        <translation>Najchętniej binarne</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="133"/>
        <source>Always compile</source>
        <translation>Zawsze kompiluj</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="135"/>
        <source>Get root rights with:</source>
        <translation>Prawa roota przez:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="136"/>
        <source>sudo or doas, whichever is installed</source>
        <translation>sudo lub doas, zależnie co jest</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="137"/>
        <source>Kernels to keep:</source>
        <translation>Ile jąder zostawiać:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="138"/>
        <source>How many of the newest kernels stay when old ones are deleted. The running one always stays.</source>
        <translation>Ile najnowszych jąder zostaje przy usuwaniu starych. Działające zostaje zawsze.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="139"/>
        <source>Hours to keep the list of updates:</source>
        <translation>Ile godzin pamiętać listę aktualizacji:</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="139"/>
        <source>Do not keep</source>
        <translation>Nie pamiętaj</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="140"/>
        <source>Only if nothing changes. Otherwise the list is made again right away.</source>
        <translation>Tylko gdy nic się nie zmienia. W przeciwnym razie lista od razu powstaje od nowa.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="141"/>
        <source>Cleaning also deletes old kernels</source>
        <translation>Czyszczenie usuwa też stare jądra</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="142"/>
        <source>Use yay for packages from the AUR</source>
        <translation>Używaj yay do pakietów z AUR</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="194"/>
        <source>Cannot read the settings. This needs altpkg 1.9.0 or newer.</source>
        <translation>Nie można odczytać ustawień. Potrzebny jest altpkg 1.9.0 lub nowszy.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="237"/>
        <source>Saving…</source>
        <translation>Zapisywanie…</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="249"/>
        <source>Saved. The page, the language and the check at the start change with the next start.</source>
        <translation>Zapisano. Zakładka na start, język i sprawdzanie przy starcie zmienią się po ponownym uruchomieniu.</translation>
    </message>
    <message>
        <location filename="../src/settingspage.cpp" line="255"/>
        <source>Not saved: %1</source>
        <translation>Nie zapisano: %1</translation>
    </message>
</context>
<context>
    <name>TerminalWindow</name>
    <message>
        <location filename="../src/terminalwindow.cpp" line="30"/>
        <source>&amp;Close</source>
        <translation>&amp;Zamknij</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="30"/>
        <source>&amp;Show error</source>
        <translation>&amp;Pokaż błąd</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="38"/>
        <source>Opens the logs at the line that most likely tells what went wrong</source>
        <translation>Otwiera dzienniki w miejscu, które najpewniej mówi, co poszło nie tak</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="47"/>
        <source>Terminal</source>
        <translation>Terminal</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="111"/>
        <source>Running: %1</source>
        <translation>Trwa: %1</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="138"/>
        <source>Removing %1 of %2: %3</source>
        <translation>Usuwanie %1 z %2: %3</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="138"/>
        <source>Installing %1 of %2: %3</source>
        <translation>Instalowanie %1 z %2: %3</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="157"/>
        <source>Interrupted: %1</source>
        <translation>Przerwano: %1</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="159"/>
        <source>Finished: %1</source>
        <translation>Zakończono: %1</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="161"/>
        <source>Failed or cancelled (exit code %1): %2</source>
        <translation>Błąd lub anulowano (kod wyjścia %1): %2</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="175"/>
        <source>Operation in progress</source>
        <translation>Operacja w toku</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="175"/>
        <source>The package manager is still running.</source>
        <translation>Menedżer pakietów jeszcze działa.</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="177"/>
        <source>Interrupt</source>
        <translation>Przerwij</translation>
    </message>
    <message>
        <location filename="../src/terminalwindow.cpp" line="178"/>
        <source>Keep running</source>
        <translation>Nie przerywaj</translation>
    </message>
</context>
<context>
    <name>TestingInstaller</name>
    <message>
        <location filename="../src/testinginstaller.cpp" line="16"/>
        <source>%1 cannot be installed.</source>
        <translation>Nie można zainstalować %1.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="28"/>
        <source>Nothing was added or installed.</source>
        <translation>Niczego nie dopisano ani nie zainstalowano.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="64"/>
        <source>Testing packages are needed, which are less tested than stable ones and may have bugs, to install: %1</source>
        <translation>Potrzebne są pakiety testowe, słabiej sprawdzone niż stabilne i mogące zawierać błędy, aby zainstalować: %1</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="66"/>
        <source>Other USE flags are needed to install: %1</source>
        <translation>Potrzebne są inne flagi USE, aby zainstalować: %1</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="91"/>
        <source>%1 (binary package)</source>
        <translation>%1 (paczka binarna)</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="92"/>
        <source>%1 (built from source)</source>
        <translation>%1 (budowany ze źródeł)</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="106"/>
        <source>These USE flags will be set in package.use:

%1

You find them in the tab USE flags.</source>
        <translation>W package.use zostaną ustawione flagi USE:

%1

Znajdziesz je w zakładce Flagi USE.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="112"/>
        <source>and %1 more</source>
        <translation>i jeszcze %1</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="113"/>
        <source>These installed packages will be installed again:

%1</source>
        <translation>Te zainstalowane pakiety zostaną zainstalowane ponownie:

%1</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="115"/>
        <source>Testing package</source>
        <translation>Pakiet testowy</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="115"/>
        <location filename="../src/testinginstaller.cpp" line="142"/>
        <source>USE flags</source>
        <translation>Flagi USE</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="69"/>
        <source>%1 is a testing package. It is less tested than stable ones and may have bugs.</source>
        <translation>%1 to pakiet testowy. Jest słabiej sprawdzony niż stabilne i może zawierać błędy.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="100"/>
        <source>This will be added to package.accept_keywords:

%1

Later testing versions will be accepted too. You find these entries in the tab Testing, where you can remove them after uninstalling the package.</source>
        <translation>Do package.accept_keywords zostanie dopisane:

%1

Dotyczy to też późniejszych wersji testowych. Te wpisy znajdziesz w zakładce Testowe, gdzie możesz je usunąć po odinstalowaniu pakietu.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="71"/>
        <source>%1 needs other USE flags.</source>
        <translation>%1 wymaga innych flag USE.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="70"/>
        <source>%1 needs testing packages. They are less tested than stable ones and may have bugs.</source>
        <translation>%1 wymaga pakietów testowych. Są słabiej sprawdzone niż stabilne i mogą zawierać błędy.</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="142"/>
        <source>Testing branch</source>
        <translation>Gałąź testowa</translation>
    </message>
    <message>
        <location filename="../src/testinginstaller.cpp" line="121"/>
        <source>Add and install…</source>
        <translation>Dopisz i zainstaluj…</translation>
    </message>
</context>
<context>
    <name>TestingPage</name>
    <message>
        <location filename="../src/testingpage.cpp" line="19"/>
        <source>Select &amp;not installed</source>
        <translation>Zaznacz &amp;niezainstalowane</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="20"/>
        <source>&amp;Change flags…</source>
        <translation>&amp;Zmień flagi…</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="21"/>
        <source>&amp;Remove from the list…</source>
        <translation>Usuń z &amp;listy…</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="24"/>
        <source>Packages that may be installed from the testing branch of Gentoo (package.accept_keywords). Their entries stay here after you remove a package, until you remove them too. Nothing is uninstalled here.</source>
        <translation>Pakiety, które wolno instalować z gałęzi testowej Gentoo (package.accept_keywords). Po odinstalowaniu pakietu jego wpis tu zostaje, dopóki też go nie usuniesz. Tutaj niczego się nie odinstalowuje.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="27"/>
        <source>USE flags of single packages (package.use). Their entries stay here after you remove a package, until you remove them too. All entries of a package are removed together.</source>
        <translation>Flagi USE pojedynczych pakietów (package.use). Po odinstalowaniu pakietu jego wpisy tu zostają, dopóki też ich nie usuniesz. Wszystkie wpisy pakietu są usuwane razem.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="32"/>
        <source>Package</source>
        <translation>Pakiet</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="32"/>
        <source>Keyword</source>
        <translation>Słowo kluczowe</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="32"/>
        <source>State</source>
        <translation>Stan</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="32"/>
        <location filename="../src/testingpage.cpp" line="199"/>
        <source>USE flags</source>
        <translation>Flagi USE</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="41"/>
        <source>Shows all USE flags of the selected package, to turn them on and off. Not for entries with a version, a slot or a *.</source>
        <translation>Pokazuje wszystkie flagi USE wybranego pakietu, żeby je włączać i wyłączać. Nie działa dla wpisów z wersją, slotem lub *.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="76"/>
        <source>Not removed: %1</source>
        <translation>Nie usunięto: %1</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="84"/>
        <source>Loading…</source>
        <translation>Wczytywanie…</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="106"/>
        <source>Other entries</source>
        <translation>Inne wpisy</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="114"/>
        <source>not installed</source>
        <translation>niezainstalowany</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="115"/>
        <source>installed</source>
        <translation>zainstalowany</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="131"/>
        <source>No testing packages are accepted.</source>
        <translation>Brak dozwolonych pakietów testowych.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="132"/>
        <source>No USE flags are set for single packages.</source>
        <translation>Brak flag USE dla pojedynczych pakietów.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="133"/>
        <source>Entries: %1</source>
        <translation>Wpisy: %1</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="199"/>
        <source>Testing packages</source>
        <translation>Pakiety testowe</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="200"/>
        <source>Some of these entries are still in use. Remove them anyway?</source>
        <translation>Niektóre z tych wpisów są nadal używane. Usunąć je mimo to?</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="206"/>
        <source>and %1 more</source>
        <translation>i jeszcze %1</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="207"/>
        <source>%1

The packages stay installed, but the next update may replace them with an older stable version or report a problem.</source>
        <translation>%1

Pakiety pozostaną zainstalowane, ale następna aktualizacja może je zastąpić starszą, stabilną wersją albo zgłosić problem.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="209"/>
        <source>%1

The packages stay installed, but the next update may install them again without these flags or report a problem.</source>
        <translation>%1

Pakiety pozostaną zainstalowane, ale następna aktualizacja może je zainstalować ponownie bez tych flag albo zgłosić problem.</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="213"/>
        <source>Remove</source>
        <translation>Usuń</translation>
    </message>
    <message>
        <location filename="../src/testingpage.cpp" line="229"/>
        <source>Removing…</source>
        <translation>Usuwanie…</translation>
    </message>
</context>
<context>
    <name>TrayIcon</name>
    <message>
        <location filename="../src/trayicon.cpp" line="17"/>
        <source>&amp;Open AltPkg</source>
        <translation>&amp;Otwórz AltPkg</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="19"/>
        <source>&amp;Check for updates</source>
        <translation>&amp;Sprawdź aktualizacje</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="20"/>
        <source>S&amp;ynchronize repositories</source>
        <translation>S&amp;ynchronizuj repozytoria</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="22"/>
        <source>&amp;Quit</source>
        <translation>&amp;Zakończ</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="47"/>
        <source>Updates available: %1</source>
        <translation>Dostępne aktualizacje: %1</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="47"/>
        <source>No updates</source>
        <translation>Brak aktualizacji</translation>
    </message>
    <message>
        <location filename="../src/trayicon.cpp" line="58"/>
        <source>and %1 more</source>
        <translation>i jeszcze %1</translation>
    </message>
</context>
</TS>
