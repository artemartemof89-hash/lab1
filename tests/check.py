"""Проверка консольного справочника на временном файле."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1] if len(sys.argv) > 1 else 'build/phonebook').resolve()


def run(*lines, invalid=False):
    result = subprocess.run([exe, db], input='\n'.join((*lines, '0', '')),
                            encoding='utf-8', capture_output=True, timeout=10, check=True)
    if bool(result.stderr) != invalid:
        raise RuntimeError(result.stderr or 'Ошибочные данные приняты')
    return result.stdout


def check(ok, name):
    if not ok:
        raise RuntimeError(name)
    print('OK', name)


with tempfile.TemporaryDirectory() as folder:
    db = Path(folder) / 'test.txt'
    for i, first, last, email, phone in [
        (1, 'Анна', 'Яковлева', 'anna@example.com', '+79111234567'),
        (2, 'Иван', 'Белов', 'ivan@example.com', '+79111234568'),
    ]:
        out = run('3', first, last, '', '', '29.02.2000', email, phone, '1', '')
        check(f'Добавлен контакт №{i}.' in out, f'Добавление №{i}')
    out = run('1', '', '')
    check(out.count('ID: ') == 2 and '+79111234567' in out and '29.02.2000' in out,
          'Чтение файла после перезапуска')
    check(out.index('Белов') < out.index('Яковлева'), 'Сортировка по фамилии')
    out = run('2', 'яКов', '1 2', '', '')
    check('ID: 1' in out and 'ID: 2' not in out, 'Поиск по двум полям без учёта регистра')
    run('4', '1', 'Мария', '', '', '', '', '', '')
    check('Имя: Мария' in run('1', '', ''), 'Изменение и сохранение')
    before = db.read_bytes()
    run('3', 'Тест', 'Тест', '', '', '29.02.1900', invalid=True)
    check(db.read_bytes() == before, 'Отклонение неверной даты')
    run('5', '1')
    out = run('1', '', '')
    check('ID: 1' not in out and 'ID: 2' in out, 'Удаление только выбранного контакта')
