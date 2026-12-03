# Проверка 04.12.2026 (Москва)

Команда: Scripts/Verify-Assignment.ps1. Код завершения: 0.

Реальные BP_Vehicle и WBP_EngineDashboard, BeginPlay компонентов, Blueprint-события кнопок и ползунка. Шаги симуляции задаются явно; это не визуальный прогон всех сценариев в PIE.

```text
[2026.12.03-21.46.50:303][  0]LogTemp: Display: PASS 1 both off
[2026.12.03-21.46.50:303][  0]LogTemp: Display: PASS 1 A fuel actual=10.000000 expected=10.000000
[2026.12.03-21.46.50:304][  0]LogTemp: Display: PASS 1 B fuel actual=10.000000 expected=10.000000
[2026.12.03-21.46.50:304][  0]LogTemp: Display: PASS 1 A temperature actual=20.000000 expected=20.000000
[2026.12.03-21.46.50:304][  0]LogTemp: Display: PASS 1 B temperature actual=20.000000 expected=20.000000
[2026.12.03-21.46.50:304][  0]LogTemp: Display: PASS 1 construct selects A
[2026.12.03-21.46.50:325][  0]LogTemp: Display: PASS 2 fuel actual=8.200000 expected=8.200000
[2026.12.03-21.46.50:325][  0]LogTemp: Display: PASS 2 heat actual=35.000000 expected=35.000000
[2026.12.03-21.46.50:329][  0]LogTemp: Display: PASS 2 stopped fuel actual=8.200000 expected=8.200000
[2026.12.03-21.46.50:329][  0]LogTemp: Display: PASS 2 cooled actual=20.000000 expected=20.000000
[2026.12.03-21.46.50:349][  0]LogTemp: Display: PASS 3 overheat stops
[2026.12.03-21.46.50:349][  0]LogTemp: Display: PASS 3 fuel actual=2.000000 expected=2.000000
[2026.12.03-21.46.50:349][  0]LogTemp: Display: PASS 3 immediate restart blocked
[2026.12.03-21.46.50:353][  0]LogTemp: Display: PASS 3 cooled restart
[2026.12.03-21.46.50:361][  0]LogTemp: Display: PASS 4 depleted actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:361][  0]LogTemp: Display: PASS 4 stopped
[2026.12.03-21.46.50:361][  0]LogTemp: Display: PASS 4 restart blocked
[2026.12.03-21.46.50:379][  0]LogTemp: Display: PASS 5 simultaneous stop and hot
[2026.12.03-21.46.50:379][  0]LogTemp: Display: PASS 5 fuel zero actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:379][  0]LogTemp: Display: PASS 5 both UI warnings
[2026.12.03-21.46.50:383][  0]LogTemp: Display: PASS 6 zero load consumption actual=9.800000 expected=9.800000
[2026.12.03-21.46.50:384][  0]LogTemp: Display: PASS 6 full load consumption actual=8.800000 expected=8.800000
[2026.12.03-21.46.50:384][  0]LogTemp: Display: PASS 6 full load heating actual=30.000000 expected=30.000000
[2026.12.03-21.46.50:384][  0]LogTemp: Display: PASS 6 percent UI
[2026.12.03-21.46.50:388][  0]LogTemp: Display: PASS 7 B selected and off
[2026.12.03-21.46.50:388][  0]LogTemp: Display: PASS 7 B unchanged actual=10.000000 expected=10.000000
[2026.12.03-21.46.50:388][  0]LogTemp: Display: PASS 7 A continues actual=8.200000 expected=8.200000
[2026.12.03-21.46.50:388][  0]LogTemp: Display: PASS 7 snapshot on return
[2026.12.03-21.46.50:393][  0]LogTemp: Display: PASS 8 stop only B
[2026.12.03-21.46.50:393][  0]LogTemp: Display: PASS 8 exactly one selected state subscription
[2026.12.03-21.46.50:393][  0]LogTemp: Display: PASS 8 B fuel remains actual=9.480000 expected=9.480000
[2026.12.03-21.46.50:393][  0]LogTemp: Display: PASS 8 A keeps burning
[2026.12.03-21.46.50:395][  0]LogTemp: Display: PASS 9 missing tank safe and independent
[2026.12.03-21.46.50:395][  0]LogTemp: Display: PASS 9 missing tank UI
[2026.12.03-21.46.50:405][  0]LogTemp: Display: PASS frame independence dt=0.0333333 simultaneous flags
[2026.12.03-21.46.50:405][  0]LogTemp: Display: PASS frame independence empty actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:405][  0]LogTemp: Display: PASS frame independence threshold actual=100.000000 expected=100.000000
[2026.12.03-21.46.50:441][  0]LogTemp: Display: PASS frame independence dt=0.0069444 simultaneous flags
[2026.12.03-21.46.50:441][  0]LogTemp: Display: PASS frame independence empty actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:441][  0]LogTemp: Display: PASS frame independence threshold actual=100.000000 expected=100.000000
[2026.12.03-21.46.50:445][  0]LogTemp: Display: PASS frame independence dt=1.0000000 simultaneous flags
[2026.12.03-21.46.50:445][  0]LogTemp: Display: PASS frame independence empty actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:445][  0]LogTemp: Display: PASS frame independence threshold actual=100.000000 expected=100.000000
[2026.12.03-21.46.50:448][  0]LogTemp: Display: PASS frame independence dt=3.0000000 simultaneous flags
[2026.12.03-21.46.50:448][  0]LogTemp: Display: PASS frame independence empty actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:448][  0]LogTemp: Display: PASS frame independence threshold actual=100.000000 expected=100.000000
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS repeated start stop remains usable
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS negative fuel request rejected actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS NaN fuel request rejected actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS invalid requests leave stock actual=10.000000 expected=10.000000
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS load upper clamp actual=10.000000 expected=10.000000
[2026.12.03-21.46.50:451][  0]LogTemp: Display: PASS load lower clamp actual=0.000000 expected=0.000000
[2026.12.03-21.46.50:452][  0]LogTemp: Display: ASSIGNMENT_VERIFICATION_FINISHED errors=0 (real components + compiled Blueprint events, deterministic ticks; visual PIE separate)
```
