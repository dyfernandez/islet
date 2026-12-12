// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a busca de links no texto de um aviso.
#include <QtTest>

#include "core/linkextractor.h"

class TestLinkExtractor : public QObject
{
    Q_OBJECT

private slots:
    void find_data();
    void find();
    void host_data();
    void host();
};

void TestLinkExtractor::find_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");

    QTest::newRow("https simples") << "Veja https://exemplo.com/pagina agora" << "https://exemplo.com/pagina";
    QTest::newRow("http") << "http://exemplo.com" << "http://exemplo.com";
    QTest::newRow("www vira https") << "Acesse www.exemplo.com.br/oferta" << "https://www.exemplo.com.br/oferta";
    QTest::newRow("ponto final da frase") << "Veja https://exemplo.com/x." << "https://exemplo.com/x";
    QTest::newRow("vírgula e exclamação") << "Olha https://exemplo.com/x, ou https://b.com!" << "https://exemplo.com/x";
    QTest::newRow("entre parênteses") << "(https://exemplo.com/x)" << "https://exemplo.com/x";
    QTest::newRow("parêntese que faz parte") << "https://pt.wikipedia.org/wiki/Foo_(bar)" << "https://pt.wikipedia.org/wiki/Foo_(bar)";
    QTest::newRow("com consulta e âncora") << "https://exemplo.com/a?b=1&c=2#topo ok" << "https://exemplo.com/a?b=1&c=2#topo";
    QTest::newRow("maiúsculas") << "HTTPS://EXEMPLO.COM/X" << "HTTPS://EXEMPLO.COM/X";
    QTest::newRow("pega o primeiro") << "https://a.com e https://b.com" << "https://a.com";
    QTest::newRow("pula o inválido e pega o seguinte") << "javascript:alert(1) https://ok.com" << "https://ok.com";
    QTest::newRow("em várias linhas") << "Pedido enviado\nRastreio: https://rastreio.exemplo.com/8F3K2" << "https://rastreio.exemplo.com/8F3K2";

    // Nunca.
    QTest::newRow("sem link") << "Vamos almoçar hoje?" << "";
    QTest::newRow("outro esquema") << "file:///etc/passwd e ftp://exemplo.com e javascript:alert(1)" << "";
    QTest::newRow("mailto") << "mailto:fulano@exemplo.com" << "";
    QTest::newRow("usuário embutido esconde o destino") << "https://banco.com@golpe.example/login" << "";
    QTest::newRow("sem domínio de verdade") << "http://localhost:8080/x" << "";
    QTest::newRow("só o esquema") << "https://" << "";
    QTest::newRow("texto vazio") << "" << "";
}

void TestLinkExtractor::find()
{
    QFETCH(QString, text);
    QFETCH(QString, expected);
    QCOMPARE(LinkExtractor::find(text), expected);
}

void TestLinkExtractor::host_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("expected");
    QTest::newRow("comum") << "https://rastreio.exemplo.com/p/1" << "rastreio.exemplo.com";
    QTest::newRow("porta e consulta não entram") << "https://exemplo.com:8443/x?y=1" << "exemplo.com";
    QTest::newRow("sósia vira punycode") << QString::fromUtf8("https://раураl.com/x") << "xn--l-7sba6dbr.com";
    QTest::newRow("vazio") << "" << "";
}

void TestLinkExtractor::host()
{
    QFETCH(QString, url);
    QFETCH(QString, expected);
    QCOMPARE(LinkExtractor::host(url), expected);
}

QTEST_MAIN(TestLinkExtractor)
#include "tst_linkextractor.moc"
