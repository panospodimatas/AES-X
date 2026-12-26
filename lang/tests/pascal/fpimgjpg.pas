program fpimgjpg;
{$MODE OBJFPC}{$H+}
{ JPEG images: files of every kind read (made by another program), and written with every setting }
uses
  SysUtils, Classes, Base64, FPImage, FPReadJPEG, FPWriteJPEG;

const
  Names: array[0..9] of string = ('4:2:0', '4:2:2', '4:1:1', 'mixed, a scan each, restarts', 'two scans', 'no JFIF', 'cut off', 'gray', 'CMYK', 'YCCK');

function Data(I: Integer): string;
begin
  Result := '';
  case I of
    0:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAIICwsECgoJAwwJDAsFAwkICAEBCggEBQIGCgIGBwsGAwYGAgwLCgUGCQgCAgsHAQIJ'
        + 'CggIAQoMCQQLBAUMDAkBBAYIDAwGBAMJDAcLAQoCBwMFBQgKAQMKCAYKCwEBAgUHCgkGDAoMBQsHBwEJBgkJCwwBAQgCCwsHAgQL'
        + 'BAkECf/AABEIABAAEQMBIgACEQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/3QAEAAP/'
        + '2gAMAwEAAhEDEQA/AM7Eenf8TT/P/Lv/AMg//P8AyEP+fCqt3Hqn+kyG+/6CH+bT/uJf+AP/AC5f6R/x6tq7Sy3Lan/Cl9XzL2f+'
        + 'wf8AQV9d+pfvP9k/8of9g/8As3+4/wC8/wC09OY0cvrZhHBRw3/gX8n1HLP+E3/1Y/8ACX/2C5d/0AlT/P8An/wGp/8AxLf8/wCf'
        + '/uP/AMA6xv7OtkNg2oX99/x4f9sv+fP/ALZW3+g/8fP/AILftVVIPJEn21U/49f+nT/r1/7hv/Hh/wCC/wD5h+mR/a/9AxFgcTiP'
        + '9g9n/wDLP6rn/9k=';
    1:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAQJBAwEAgkEBgMLCwsIDAkLDAQJAgEKBAUHBAwECwgCCAIEBAkIBQoIBgwJBQMJCAkB'
        + 'BQQLCgoKBgMKCwsMDAQBAwoDCQsDAgMLCwILCwkMBgwLBAIHDAYGCQkGBAEDCwIHBAMKDAwMDAwHBwoEBgwJCQgFCAMHCAYHAwUK'
        + 'CQkJBf/AABEIAAUAAwMBIQACEQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAMAwEA'
        + 'AhEDEQA/AKH+f1/7Zf8AyDVP5f8Aj2v67P8AYjXBV8LfB8mB/wDdn/kV/wDCZif/ADHf8Kn/AHLdz//Z';
    2:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAwFCwILAgsCAgwDDAoIDAQEAgoCCgoJAgIDCwUKDAELBQIIBAIEBAwIAQgHCgwGBQcI'
        + 'AQYEBAoDCAYGAgQLAgsBCQIHBggDCgQEAgsJDAYMBQoGAwwHBgIEBwUGBAEDDAgHBwsEBwMFBQUCBwsMBAQDAgYJBQULBwICBQoH'
        + 'BgMJCf/AABEIAAUAAwMBQQACEQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAMAwEA'
        + 'AhEDEQA/AILem9H+2fbf9A//AIX/AI+f0/z/AKHWZbapHa2F1e+Z/n/05y/8xD/iZf2pe2vk/wBnfc+yGqv+f8/9c6wPK+s/uva/'
        + '1/16/wBr/r/l9/aJ/9k=';
    3:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAoMCAgJBggMAgUBBQcHCAsLCQMFCwwFCgwBCQoCCAwCBggCBQwICQcMCAMMCAgJAQIL'
        + 'CwIKCAEBCQoGAwEJDAgBBQILBggCAwQDCgkCBwILAgcEAgYBBggJCQgMBQcLCQEKBAMDAQgFCAIJBAoBCwQBDAoDAQoDAgEJAgUB'
        + 'CAwGAf/AABEIACEAKAMBIgACIgEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/3QAEAAL/'
        + '2gAIAQEAAD8Apf8AUUvv8/5/8ka0bT7f/n/9mv/Qm/6/azvs3CXOqXP9o/2h/wA+n9m/ZM2H+x/1D/3v+f8AVf/RwrqtLF9+68n/'
        + 'AL7/AMj/AMFlf//Sq3t5ql/Jpum/2l/xLf8A24+wf6Z/x+/88/8AkF/2n5X/AG5/8ulJX//Txa1q/9Rn+mf+23yVDePdW/8A+r/P'
        + '9m1//9XDqWv/1sH+5WfX/9fif8/5/wCu1Rf2jqf+f8/5/wBHr//Q4hKir//R5tPL82zuZo/7Q/5e7K18j/lr/wBxT/Sf9T6/8f3/'
        + 'ABNP+nioLn/iaV//0uDo/tCv/9PlLj7Fbbb6/wBR/wC/X/YQ/wCol9t8s/6Be/8AYT/49/8ASoq//9oACAECEQA/APRwcsL9cy7E'
        + 'YLGZp/0LcZ/yMv8Acv8AwH2P+5/U/wD0o8nk0/26X9f+pv8Aaf8AXp//0OM5D//R8P8Ar+v/ADHnn/1/z6/6gv6/8sj/0vn/APhO'
        + 'FWzDEum8Ri8dS/efa/7GHJD/AJF3/T3/ALCf/UH/AGv/0+f+v6/r9weWf//U+Y/7ljuhPH/V/wCzMdmX7nK8x/6GOKzTl/8ACr/n'
        + '37n/ACK8bgPqkP4v/MUf/9U//ln/AM6/6/5mJ6B//9asdjf+FKlh8FjP+v8A9doYb/51/wC5/wDMb/F8v+FAn3f+fP8AXu//ACv/'
        + 'AJgfr5//1+v/AKmP9f8ATr3z0v3+Mq/w/wCv60/r64f/0PSOA//Rz/3f+0/+Ew3n/wAJn1T/AITv/Mp/0NP+hX/3CP/S3/2P+N/a'
        + 'h6eMxeOzStUy3NM0/wDCv/mYf9AeXfUv+YDp7H2ntswtyH//09/4h//aAAgBAxEAPwDX+J/yM/8AhP8A/Vj/AM+f/vD+v7MO/nxG'
        + 'LliYfX/98/5GWL/8p/2f/wDb+3/6BY/VP+Ew/9D6z/l1/wAKn/y0jHZdltfCYLLsH/zC/wDUwxn/ACMf/UX/AJjZf8wn1P8A5ef8'
        + 'KB//0fU/3761jv1/+d3/AEA/9TT5nmn/0n/2M/a//aHrfX/8v6/s8//T+p/r+v6/3E//2Q==';
    4:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAkHCwUKBgUGAwEHCAYICAYICwQEAwwCCwoLCQMDAQoHBwoMBAoIAQUMAwsIDAEDBQgG'
        + 'BQcKCAwMCgYFCwYKBggBAgUFBwcJCAQDBgcCAwYEAQYDBwECAQIBDAQJBwQHCQIMAQgGCQEHAwsEAQIGDAoCAwMGAgUHAQcCBAQL'
        + 'CwULA//AABEIABQAMgMBIgACEQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAIAQEA'
        + 'AD8Au/5/4+ap/wDPb+zP8/5//hKXz/sv/L5VinWOn/8AIR1Ev/n/AD/5Nf8AlUzv+Pb7N/n/AMqFUYf+Xn7X/wAxP/P/AFDv/kD/'
        + 'ANIaj/6ilWbr97LL/wC3/wD4Cf5/s/8A/jtKsuqf+f8A3IVmX3kf2ZdWWm6Z/wAfHyf8gv8A3f8Aj9+x/wDTx/y//wDTjB/Z327/'
        + 'AIle7VqLTodLSXUraH/kF/8AgF/xMrvn73+q/wCfn/0vs/8AkH/6ZsahcxfbtTfTL/8A3v8Ajw/9G9/+JZ/n93Vb/n8qCpl/6ia/'
        + '8ef+bX/gP8H+z/6S0Khr/9oACgICEQMRAD8A7/6/r/1AI/rlNf8AubPPxtLEZpjZYbLcs/uf/wAH/v8Agffwv1r/AMusx/685YzM'
        + 'sPP6r9WxH/3p/wCY7/n1/v8A/wAKf8lIwx//AFH/ANf1/X/L45fqWNxWWYieYYb/AJF/+wf8i/8A3X2f+yYHHf2Z/wDOv/evrf8A'
        + 'zC/7yYmR7H+/f1/4Sf8A3mO/tMu+vQ/rM/8AyX+v+gH4z0zyMTVhiMPT9tD/AK+f8J31P/uqf2d/B/8AMX9d/wCo3MCuXBV8BmOV'
        + '5lhPqv8A3G93/mKof+7GY/2bT/2P/b/738D0jpy4/9k=';
    5:
      Result := '/9j/2wCEAAcHCAoICAoDBwcHBQYFBAoDAQgBAgkMBwUMBQwLAwoGBAgIBgEHAwQJBgkGBggHBwsECAIDAwwJAgsCDAQDCggBBAIG'
        + 'BQcEAwYBBQcLCgoKAwQGCwYIBAQIBgEGBgsIAgYFCwUHAwECCwYDAQgGBwUIDAYIBgEFCQEFBQMDCAEMDP/AABEIABQAFAMBEQAC'
        + 'EQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAABAgMEBQYHCAkKCxAAAgEDAwIE'
        + 'AwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpT'
        + 'VFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ'
        + '2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIygQgUQpGhscEJIzNS8BVictEK'
        + 'FiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SFhoeIiYqSk5SVlpeYmZqio6Sl'
        + 'pqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAMAwEAAhEDEQA/ANas/wDsWnl4b6rj'
        + 'Mzn9UzT/AGf/AJFf1D/mE/6d/vf+YD/l9hf+fH1j6r9V9qZn/QT+xf8AT1/2D/8AoF//AHd/zwrSnluNWAyvLcuwP/Mt/g/+HT/k'
        + 'Yf19d/2/95hcyOTLf7Ly/wCo5jzf/d/j/s//AKi/b/xsd/1EULb/ANne/pU6+V4H+y8Hjcz/AOY2p/zC6/2l/v8AXl/6q/43108v'
        + 'K45XhKc8PmGN/wCvmKl8Psv+Rb+6/wCvVX/kYf7b/wBhP+0/2YH/AD20yvKzPELE4zGZdgqP/Yd/0NJ/18H/AJYUf9gqHN/aeWk/'
        + '/Lh/er0f9jCh/v8A7PFf9BX9f+q8P4P9R/n/AFleyH/QR/8Ag3+sUVK9M9P/AITS7p+o/Y/8/uv8/wCfOryDml9S/wBj/rv/ANR3'
        + '9f8ACd/2CEn/AC/f/Iv/AG611C/tLBYT99S/r4P/ACt/2+f/2Q==';
    6:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAoHCwUGBwUJCAcCBQkDBgUKBwcLAwYEBAMICAkECwsBCAIIAwQBBAoCBQsFCAEJBQMM'
        + 'CgIFCAQBCAEHBgQHAwkBBgwJBQoJAgwBCwMDCQELBAsJDAsBAQoEBQoDCgMFCgUHCwkHAQMKAggIBwoJBAoDCgoIBwMBCgUKAgQJ'
        + 'BAkFAf/AABEIAFAAUAMBIgACEQEDEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAAB'
        + 'AgMEBQYHCAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJico'
        + 'KSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5'
        + 'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIy'
        + 'gQgUQpGhscEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SF'
        + 'hoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/3QAEAAX/'
        + '2gAMAwEAAhEDEQA/AKVl9uurvTI7ax+1f2da2HneV/8Auv8AoJ/8+Xk/8/X+7r1nf8Sz+GqtOtHF/WK/133v6/r+v+Rn5v8A3Kf+'
        + 'ov8A+D80/wCZphf+ph/zNC3/ANxCsrUofsul7P8ARv8A+Wf2ZV61NxbX+qX6ap9z/tz+1N/s/wDsv7m86Ve/z/1DMf8AxFR/u31z'
        + 'MP3/APX/AII/6mdD/a//AHEdhk1X/wCwbVj/AJYeV/n/AD/n+KpYP8/5/wA/8flet7vtP9k/9I/27+v/AJ2/2eR/wofv/wCv+hmO'
        + '/wCnD/P+f9N/s+pvsVVP+ef2P/P/AD+VleRb/ZorS51P/tyg/wDTp/Zn/Pe5/wCYdH/z+/8AMR8//iaVj7SP722I/wC5/wDr/kW4'
        + 'I9n+v6//AHZl0f2dn+zNTsb+51T9xP8A2f8A6Z/p3/P3/rv/AE2aj/16f8hGih5dPn0v+0VP/QPl/wA/5uPJ/ff6R9samcB//9Dg'
        + '60vt0v2vT/8AP/Ez/h/59P8AWf8AkpWb/p3/AD7fwf51P/uGf5/4+6L77ev/ACz/AM/J/wCRPz/5CH/YQq4Y2rl2By7B/U4f77/t'
        + 'mO/5GnLz/wDlp9n/AMLJ/wCx/wBnnb/2F/1/5cf1/wCUyRtR+5p39l/5P/Tfyu9XP+wf/n/P/PWtT/P+f/Av+y/+W9Ortp5Z9WwH'
        + '1bG4r/cuX/a/90/3T6x/wmf1/wAi7/sD/ieN/vA6w/z/AJ/z/wAt/v1mf8e+mf5/3KT7H/alnBptn/vf8u//AE+/Y9S/8Dv9Ej/s'
        + 'v/j3/wCuf/EwqnZ/a9M/2fX/AJCf+f8AyF/yE6rA/wDQrwZ2Ff7Zff8AH/s/9yX/ABMPtMn/AF3q/Wt/Zv8A1Df8+TVX/P8A++rT'
        + '/oZfXf8AmL/9RP8A5T//ACzDnrU8TOhhsuwuO/6F3/UHf3+f/mH/AN8/tH6j+4/3ih9f/wCReZ3/AF+/8hG2q4uoaXvuNTu7PUv7'
        + 'S/4+f+ev/IT/AIv+W3+if2pdf8+X/Ey/6aVs/wCf8/5/56VWhury0urO9M//AEDP+YXDqf8A20/8D/8AoI/6dcf8hH/S61/r+v8A'
        + '78MP9jrfW80/P/3S/wDCbLf9vP/R5n+0JP8AjxjvP8/7f+f92tH/AJdqtf8AEs/tS6T+y/8AP+fL/wDcZVLU/Lt7HS/t9t/x7f8A'
        + 'HxH9r/6CWqf9wz/wZf6P/wBQ/wBvo8tPWwPP9RofuP6/r/8AiCP7fZS/2hc2159o/wCYb9nl/wCQn/z2/wCgh/qb39z/AO0v+Wmq'
        + 'U7/p0t60f/t1Xf8AP26vJH/P/wBAX9f1/wCG8zZ/s+o3+m/2fL/z1/s2x/4ln7v/AE3z/wDlw/4+/P8A/Kb/AMTT7H/0E6leDZ5M'
        + 'uqX/APFcf6BqH/H1pf8A3C/+PfyP/Sf/AIlv/TrTdMsbvTZWf955/wBj0z/x3/oKf/H4rS6/8cqSuH2/t8Ti/q1dUPy/5Gn+y/8A'
        + '8B+6/wC6kT/2FmZqVhAlvdx3Oo/Y9P8A+Pj/AK9v3/8A0D/9G07/AD/1zqf/AD/n/l2/z/yC/wDQagfyj/7J8n/PD/P/AED/APt7'
        + 'qf8A8C68j6v/ALxz/wBf1hff/r+0jk/sv/n9/X9f/g==';
    7:
      Result := '/9j/4AAQSkZJRgABAQAAAQABAAD/2wCEAAcKCAwECwYJAQMDCAoFBQMMAwILAgkHDAsCAQQKAwYJBwQBBwkEBwUHCwIJDAcJAgkD'
        + 'CQYFCgoGBAULDAsFAwQBAgkBAwkHCgIECwcEBgEECwMLCQsJCgEIAQEFCAwLCwEICwEBBAQGAQsCAgMHAgwEBAgFCwQJAQkBBwQC'
        + 'BwMEDP/AAAsIABUAHgEBEQD/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAABAgMEBQYH'
        + 'CAkKCxAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3'
        + 'ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXG'
        + 'x8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIygQgUQpGh'
        + 'scEJIzNS8BVictEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SFhoeIiYqS'
        + 'k5SVlpeYmZqio6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAIAQEAAD8AtVdr'
        + 'Xhguf9I+S9/6f/8AP/QQrJrW0/8A4/P9Lj/v/wCf/Rv+f+PqD/P+f8/+3VUf+etQXP2X7FWd/wA/t5/n/P8A4LKzf9ZUmn2fNn/p'
        + 'Gf8ARrzon/Lt/wCkP+kR/wDH9DP/ANO37n/ng37n2b+zr3/rl/02/s2v/9k=';
    8:
      Result := '/9j/2wCEAAEDCwIGCwwMBwoHBAwKAwEKAgYIDAwHCwIMBgsJCQgJCgULAgoCDAkCAwwLAwYCAQIBBggDBQYHBQMFCwUJCQsBCAID'
        + 'AQYCBgIICAYHAwcFDAYKAgwLCQYMBQQFBwYBBwMLCAgICggGDAgLBQMDCAYEBwIBCAwECgkDCgoFCQgJC//AABQIABIAGAQBEQAC'
        + 'EQEDEQEEEQH/xAGiAAABBQEBAQEBAQAAAAAAAAAAAQIDBAUGBwgJCgsBAAMBAQEBAQEBAQEAAAAAAAABAgMEBQYHCAkKCxAAAgED'
        + 'AwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdI'
        + 'SUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW'
        + '19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6EQACAQIEBAMEBwUEBAABAncAAQIDEQQFITEGEkFRB2FxEyIygQgUQpGhscEJIzNS8BVi'
        + 'ctEKFiQ04SXxFxgZGiYnKCkqNTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqCg4SFhoeIiYqSk5SVlpeYmZqi'
        + 'o6Slpqeoqaqys7S1tre4ubrCw8TFxsfIycrS09TV1tfY2dri4+Tl5ufo6ery8/T19vf4+fr/2gAOBAEAAhEDEQQRAD8Ai/6+67MN'
        + 'Qp5nmazH+zPg/hYz9xjP+Yb+v+Zn/wBQGK+snLmOW/2hh/8AZvr/APX+y/8AbmOMMx1y/A4239f1/wAvy7/p/wDrv8/5/wA/w15x'
        + '5H/QZ7X+v6/7pp1/uSnXqHH8v/2f/Us80g+1/wDPL/P+f9dXkUMyzH/Zq/1/3sRgu3/MF/zC/wDdP/8ASf8AuGP/AO/T1aEZ141K'
        + '88bgfiwuL/5/f8KVLFf2d/tJF/u2P+f+W1cn/MZ/X9f9zP8AWV+f/wBgq/r+v6/5mh43/Ut8v6/6AzI/z/n/AKca9E9b+swPTzTL'
        + 'ZZhgcNR+u/8AhV8WYYH/AHz/AGj9x7X4cDl3/gv/AJiPb+9lKl3BZX9lIvlf+lcX/ML8n+zf/JjTJP8Aj1rixuLzSrjcvzHHYX1+'
        + 'q/w/3f8Avn+0f8x2Ye9/sv8A5NR/5F5xlf8AUCa9cn9f+CDf/qWf/PT+v/Bx7H+1lv8AtKHzvuf8/v8A3DP+frn/AJfqj/qOMcy+'
        + 'p0fqmVxp/wBmYvGUv+nn/L//AGP/AKCf94/8x2H/AOv317LT1sD9d9l/tX/qF/2F/wDuwf/Z';
    9:
      Result := '/9j/7gAOQWRvYmUAZAAAAAAC/9sAhAALCQILBwIJBwsBBgMFAQoMBAMIBgUBAwcBDAsGBQgHAgYJCwMGAwEJDAoMBQUFAgcHCAwB'
        + 'BwwGAwkCCwYHBwQCAQUHAwYHBgUMAgEHCwIDCgkEAQQLCgkJBAYHAQQEBgwJBgECAgYJCQoGAwEBBQUMDAkICQUHBwQKCwoCDAoM'
        + 'BAH/wAAUCAASABgEASIAAhEBAxEBBCIB/8QBogAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoLAQADAQEBAQEBAQEBAAAAAAAA'
        + 'AQIDBAUGBwgJCgsQAAIBAwMCBAMFBQQEAAABfQECAwAEEQUSITFBBhNRYQcicRQygZGhCCNCscEVUtHwJDNicoIJChYXGBkaJSYn'
        + 'KCkqNDU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6g4SFhoeIiYqSk5SVlpeYmZqio6Slpqeoqaqys7S1tre4'
        + 'ubrCw8TFxsfIycrS09TV1tfY2drh4uPk5ebn6Onq8fLz9PX29/j5+hEAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdhcRMi'
        + 'MoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOE'
        + 'hYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADgQB'
        + 'AAIRAxEEEQA/AIN3kD7J/n/Sf8/5/wCYho/5/wA/5/6b0tY8H/Hz9nvdL/D1/wBB/wA/6NVHlYx8tdZgq3+zVP8AwGf/ALuf2f8A'
        + '8i/2P/QzzT/qWl/91H+v/UD+v94ObMszhlmKwOCx3+2f9BP/ADFYpf8AcL/Yf9n/AIf+9/8AMr/tP29v+X3N/wBhX9f1+X/UOa/8'
        + '+8tq5h/X/cn/ANDGP/MaTf8AkrUX9m/8hOo6rf8AYN/8mv8AP/grrz/9r/6Bv6/r/wAOB6n/ADG/1/X/APB5kP8Ahf8AIsonmf8A'
        + 'cidOCy322Bw2Z1s0/wCfGF/2fTLP+XH/AKl/2ZmP/Udemd/9l4HBYbE4yplf/Uu/5iv+YD/kZ/8Alv8A8KmY/wDQz/2cfb3Onf6R'
        + 'Zf8Agb/6DRWvWX/n/qG10YDMcrwFbMadXM8D/X/Xv8ub6n9X/eZieuY/xzn+sf8ACf8Avyv3GYewzH+v/wCHf/uI8/A/XsfS+sLH'
        + '/wDMy/6Cf+E7/mafWNP7Px//AFM//db/AHM1P7T/ALRvf3H/APMPt3+f+wh/yDP9VWhqH/Lp/wCDOnUn+f8AP/P/AFy+0/5Gn9f1'
        + '/wAzA8v99/wqVf8AoZf+UcT/AM+f6/8ABB7H/MD/AF/X/QPjifs/1/V/6/s08g9Q/9k=';
  end;
end;

function Sum(I: TFPCustomImage): string;
var
  X, Y: Integer;
  H: LongWord;
  C: TFPColor;
begin
  H := 0;
  for Y := 0 to I.Height - 1 do
    for X := 0 to I.Width - 1 do
    begin
      C := I[X, Y];
      H := LongWord((Int64(H) * 31 + C.Red + 3 * C.Green + 7 * C.Blue + 11 * C.Alpha) and $FFFFFFFF);
    end;
  Result := IntToStr(I.Width) + 'x' + IntToStr(I.Height) + ' ' + IntToHex(H, 8);
  if I.UsePalette then
    Result := Result + ' pal ' + IntToStr(I.Palette.Count);
end;

{ a file's size and bytes as numbers }
function Bytes(F: TMemoryStream): string;
var
  P: PByte;
  I, H: Integer;
begin
  P := F.Memory;
  H := 0;
  for I := 0 to F.Size - 1 do
    H := (H * 31 + P[I]) mod 10000019;
  Result := IntToStr(F.Size) + ' ' + IntToStr(H);
end;

function Stream(const S: string): TMemoryStream;
begin
  Result := TMemoryStream.Create;
  if S <> '' then
    Result.WriteBuffer(S[1], Length(S));
  Result.Position := 0;
end;

procedure Read(F: TMemoryStream; K: Integer);
var
  M: TFPMemoryImage;
  R: TFPReaderJPEG;
begin
  F.Position := 0;
  M := TFPMemoryImage.Create(0, 0);
  R := TFPReaderJPEG.Create;
  case K of
    1: R.Performance := jpBestQuality;
    2: R.Scale := jsHalf;
    3: R.Scale := jsQuarter;
    4: R.Scale := jsEighth;
    5:
      begin
        R.MinWidth := 7;
        R.MinHeight := 5;
      end;
  end;
  M.LoadFromStream(F, R);
  Write(' ', Sum(M), ' ', R.GrayScale, ' ', R.ProgressiveEncoding, ' ', Ord(R.Scale));
  R.Free;
  M.Free;
end;

procedure Reading;
var
  I, K: Integer;
  F: TMemoryStream;
  R: TFPReaderJPEG;
begin
  for I := 0 to {$IFDEF FPC} 6 {$ELSE} High(Names) {$ENDIF} do   { its gray is dithered, its CMYK a guess }
  begin
    F := Stream(DecodeStringBase64(Data(I)));
    R := TFPReaderJPEG.Create;
    Write(Names[I], ': ', R.ImageSize(F).X, ' ', R.ImageSize(F).Y);
    R.Free;
    for K := 0 to 5 do
      Read(F, K);
    WriteLn;
    F.Free;
  end;
  F := Stream(#$FF#$D8'hello');
  try
    Read(F, 0);
  except
    on E: Exception do
      WriteLn(Copy(E.Message, 1, 10));
  end;
  F.Free;
  F := Stream('hello');
  try
    Read(F, 0);
  except
    on E: Exception do
      WriteLn(E.ClassName, ' ', E.Message);
  end;
  F.Free;
end;

procedure Writing;
const
  Sizes: array[0..5, 0..1] of Integer = ((1, 1), (8, 8), (17, 15), (33, 18), (9, 47), (64, 24));
  Quality: array[0..3] of Integer = (75, 100, 1, 30);
var
  M: TFPMemoryImage;
  W: TFPWriterJPEG;
  F: TMemoryStream;
  I, S, K, X, Y: Integer;
  N: LongWord;
begin
  N := 12345;
  for I := 0 to High(Sizes) do
  begin
    M := TFPMemoryImage.Create(Sizes[I, 0], Sizes[I, 1]);
    for Y := 0 to M.Height - 1 do
      for X := 0 to M.Width - 1 do
      begin
        N := LongWord((Int64(N) * 1103515245 + 12345) and $7FFFFFFF);
        if I = 3 then
          M[X, Y] := FPColor(N and $FFFF, (N shr 8) and $FFFF, (N shr 13) and $FFFF)
        else if (X div 5 + Y div 7) and 1 = 0 then
          M[X, Y] := colWhite
        else
          M[X, Y] := FPColor((X * 1700) and $FFFF, (Y * 2100) and $FFFF, ((X + Y) * 900) and $FFFF);
      end;
    for S := 0 to 3 do
      for K := 0 to High(Quality) do
      begin
        W := TFPWriterJPEG.Create;
        W.CompressionQuality := Quality[K];
        W.GrayScale := S and 1 = 1;
        W.ProgressiveEncoding := S and 2 = 2;
        F := TMemoryStream.Create;
        M.SaveToStream(F, W);
        Write(M.Width, 'x', M.Height, ' ', S, ' q', Quality[K], ' ', Bytes(F));
        {$IFDEF FPC}
        if S and 1 = 0 then
        {$ENDIF}
          Read(F, K and 1);
        WriteLn;
        F.Free;
        W.Free;
      end;
    M.Free;
  end;
end;

begin
  WriteLn(ImageHandlers.Count, ' ', ImageHandlers.Extensions['jpeg graphics']);
  Reading;
  Writing;
end.
