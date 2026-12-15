#include <cctype>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Funcoes de apoio

double arredondarCentavos(double valor) {
    return floor(valor * 100.0 + 0.5) / 100.0;
}

string minusculo(const string& texto) {
    string resultado = texto;
    for (size_t i = 0; i < resultado.size(); i++)
        resultado[i] = static_cast<char>(tolower(static_cast<unsigned char>(resultado[i])));
    return resultado;
}

// compara dois textos sem diferenciar maiusculas de minusculas
bool mesmoTexto(const string& a, const string& b) {
    return minusculo(a) == minusculo(b);
}

string formatarDecimal(double valor) {
    ostringstream saida;
    saida << fixed << setprecision(2) << valor;
    return saida.str();
}

string formatarMoeda(double valor) {
    return "R$ " + formatarDecimal(valor);
}

string numeroParaTexto(double valor) {
    ostringstream saida;
    saida << valor;
    return saida.str();
}

string inteiroParaTexto(int valor) {
    ostringstream saida;
    saida << valor;
    return saida.str();
}

// Interface com as operacoes que todo carrinho precisa oferecer
class IOperacoesCarrinho {
public:
    virtual ~IOperacoesCarrinho() {}

    virtual bool adicionarItem(const string& nome, double preco, int qtd) = 0;
    virtual bool removerItem(const string& nome) = 0;
    virtual double consultarTotal() = 0;
    virtual void exibirCarrinho() = 0;
};

// Interface para os carrinhos que podem receber desconto
class IDesconto {
public:
    virtual ~IDesconto() {}

    virtual void aplicarDesconto() = 0;
};

struct Item {
    string nome;
    double preco;
    int quantidade;
};

// Classe abstrata com os dados e operacoes comuns aos carrinhos
class Carrinho : public IOperacoesCarrinho {
private:
    string codigo;
    string cliente;
    double total;
    vector<Item> itens;
    vector<string> historico;

    int buscarItem(const string& nome) const;

protected:
    bool incluirItem(const string& nome, double preco, int qtd);
    void setTotal(double valor);
    double calcularSubtotal() const;
    void listarItens() const;
    virtual void atualizarTotal();

public:
    Carrinho(const string& cod, const string& nomeCliente);

    virtual bool adicionarItem(const string& nome, double preco, int qtd) = 0;
    virtual bool removerItem(const string& nome);
    virtual double consultarTotal();
    virtual string getTipo() const = 0;

    void registrar(const string& operacao);
    void exibirHistorico() const;
    string getCodigo() const;
    string getCliente() const;
    double getTotal() const;
    int getQuantidadeItens() const;
};

Carrinho::Carrinho(const string& cod, const string& nomeCliente)
    : codigo(cod), cliente(nomeCliente), total(0.0) {
}

int Carrinho::buscarItem(const string& nome) const {
    for (size_t i = 0; i < itens.size(); i++) {
        if (mesmoTexto(itens[i].nome, nome))
            return static_cast<int>(i);
    }
    return -1;
}

bool Carrinho::incluirItem(const string& nome, double preco, int qtd) {
    preco = arredondarCentavos(preco);
    if (nome.empty() || qtd <= 0 || !(preco > 0)) {
        registrar("Falha ao adicionar produto: dados invalidos");
        return false;
    }

    int pos = buscarItem(nome);
    if (pos == -1) {
        Item novo;
        novo.nome = nome;
        novo.preco = preco;
        novo.quantidade = qtd;
        itens.push_back(novo);
        pos = static_cast<int>(itens.size()) - 1;
    } else {
        // produto repetido: soma a quantidade e mantem o preco ja cadastrado
        if (itens[pos].preco != preco)
            cout << "Esse produto ja estava no carrinho, foi mantido o preco de "
                 << formatarMoeda(itens[pos].preco) << ".\n";
        itens[pos].quantidade += qtd;
    }

    atualizarTotal();
    registrar("Adicionado: " + inteiroParaTexto(qtd) + "x " + itens[pos].nome + " ("
              + formatarMoeda(itens[pos].preco) + " cada) | total " + formatarMoeda(total));
    return true;
}

bool Carrinho::removerItem(const string& nome) {
    int pos = buscarItem(nome);
    if (pos == -1) {
        registrar("Falha ao remover " + nome + ": produto nao encontrado");
        return false;
    }

    Item removido = itens[pos];
    itens.erase(itens.begin() + pos);
    atualizarTotal();
    registrar("Removido: " + inteiroParaTexto(removido.quantidade) + "x " + removido.nome
              + " | total " + formatarMoeda(total));
    return true;
}

double Carrinho::consultarTotal() {
    registrar("Consulta do total: " + formatarMoeda(total));
    return total;
}

void Carrinho::registrar(const string& operacao) {
    historico.push_back(operacao);
}

void Carrinho::setTotal(double valor) {
    total = valor;
}

double Carrinho::calcularSubtotal() const {
    double soma = 0.0;
    for (size_t i = 0; i < itens.size(); i++)
        soma += itens[i].preco * itens[i].quantidade;
    return soma;
}

void Carrinho::atualizarTotal() {
    total = calcularSubtotal();
}

void Carrinho::listarItens() const {
    if (itens.empty()) {
        cout << "Nenhum produto no carrinho.\n";
        return;
    }

    cout << left << setw(4) << "N" << setw(22) << "Produto"
         << right << setw(5) << "Qtd" << setw(16) << "Preco unit." << setw(16) << "Subtotal" << "\n";
    for (size_t i = 0; i < itens.size(); i++) {
        cout << left << setw(4) << i + 1 << setw(22) << itens[i].nome
             << right << setw(5) << itens[i].quantidade
             << setw(16) << formatarMoeda(itens[i].preco)
             << setw(16) << formatarMoeda(itens[i].preco * itens[i].quantidade) << "\n";
    }
}

void Carrinho::exibirHistorico() const {
    cout << "\nHistorico do carrinho " << codigo << " (" << cliente << "):\n";
    for (size_t i = 0; i < historico.size(); i++)
        cout << right << setw(3) << i + 1 << ". " << historico[i] << "\n";
}

string Carrinho::getCodigo() const {
    return codigo;
}

string Carrinho::getCliente() const {
    return cliente;
}

double Carrinho::getTotal() const {
    return total;
}

int Carrinho::getQuantidadeItens() const {
    int quantidade = 0;
    for (size_t i = 0; i < itens.size(); i++)
        quantidade += itens[i].quantidade;
    return quantidade;
}

// Carrinho comum: tem limite de itens e nao tem desconto
class CarrinhoComum : public Carrinho {
private:
    int limiteItens;

public:
    CarrinhoComum(const string& cod, const string& nomeCliente, int limite);

    virtual bool adicionarItem(const string& nome, double preco, int qtd);
    virtual void exibirCarrinho();
    virtual string getTipo() const;
};

CarrinhoComum::CarrinhoComum(const string& cod, const string& nomeCliente, int limite)
    : Carrinho(cod, nomeCliente), limiteItens(limite) {
    if (limiteItens < 1)
        limiteItens = 1;
    registrar("Carrinho comum criado para " + nomeCliente + " (limite de "
              + inteiroParaTexto(limiteItens) + " itens)");
}

bool CarrinhoComum::adicionarItem(const string& nome, double preco, int qtd) {
    int vagas = limiteItens - getQuantidadeItens();
    if (qtd > vagas) {
        if (vagas == 0)
            cout << "Carrinho comum cheio (limite de " << limiteItens << " itens).\n";
        else
            cout << "O carrinho comum so tem espaco para mais " << vagas
                 << " item(ns) (limite de " << limiteItens << ").\n";
        registrar("Falha ao adicionar " + inteiroParaTexto(qtd) + "x " + nome + ": limite de "
                  + inteiroParaTexto(limiteItens) + " itens");
        return false;
    }
    return incluirItem(nome, preco, qtd);
}

void CarrinhoComum::exibirCarrinho() {
    cout << "\n--- Carrinho " << getCodigo() << " (Comum) ---\n";
    cout << "Cliente: " << getCliente() << "\n";
    cout << "Itens: " << getQuantidadeItens() << " de " << limiteItens << "\n\n";
    listarItens();
    cout << "\nTotal: " << formatarMoeda(getTotal()) << "\n";
    registrar("Carrinho exibido");
}

string CarrinhoComum::getTipo() const {
    return "Comum";
}

// Carrinho premium: sem limite de itens e com desconto sobre o total
class CarrinhoPremium : public Carrinho, public IDesconto {
private:
    double taxaDesconto;
    bool descontoAplicado;

protected:
    virtual void atualizarTotal();

public:
    CarrinhoPremium(const string& cod, const string& nomeCliente, double taxa);

    virtual void aplicarDesconto();
    virtual bool adicionarItem(const string& nome, double preco, int qtd);
    virtual void exibirCarrinho();
    virtual string getTipo() const;
};

CarrinhoPremium::CarrinhoPremium(const string& cod, const string& nomeCliente, double taxa)
    : Carrinho(cod, nomeCliente), taxaDesconto(taxa), descontoAplicado(false) {
    if (taxaDesconto < 0)
        taxaDesconto = 0;
    if (taxaDesconto > 100)
        taxaDesconto = 100;
    registrar("Carrinho premium criado para " + nomeCliente + " (desconto de "
              + numeroParaTexto(taxaDesconto) + "%)");
}

void CarrinhoPremium::atualizarTotal() {
    double subtotal = calcularSubtotal();
    if (descontoAplicado)
        setTotal(arredondarCentavos(subtotal * (1.0 - taxaDesconto / 100.0)));
    else
        setTotal(subtotal);
}

void CarrinhoPremium::aplicarDesconto() {
    if (descontoAplicado) {
        cout << "O desconto ja foi aplicado neste carrinho.\n";
        registrar("Tentativa de aplicar desconto: desconto ja aplicado");
        return;
    }
    if (getQuantidadeItens() == 0) {
        cout << "Carrinho vazio, adicione produtos antes de aplicar o desconto.\n";
        registrar("Tentativa de aplicar desconto: carrinho vazio");
        return;
    }

    double totalAnterior = getTotal();
    descontoAplicado = true;
    atualizarTotal();

    cout << "Desconto de " << numeroParaTexto(taxaDesconto) << "% aplicado. Total: "
         << formatarMoeda(totalAnterior) << " -> " << formatarMoeda(getTotal()) << "\n";
    registrar("Desconto de " + numeroParaTexto(taxaDesconto) + "% aplicado: "
              + formatarMoeda(totalAnterior) + " -> " + formatarMoeda(getTotal()));
}

bool CarrinhoPremium::adicionarItem(const string& nome, double preco, int qtd) {
    // no premium nao existe limite de itens
    return incluirItem(nome, preco, qtd);
}

void CarrinhoPremium::exibirCarrinho() {
    double subtotal = calcularSubtotal();

    cout << "\n--- Carrinho " << getCodigo() << " (Premium) ---\n";
    cout << "Cliente: " << getCliente() << "\n";
    cout << "Itens: " << getQuantidadeItens() << " (sem limite)\n\n";
    listarItens();
    cout << "\nSubtotal: " << formatarMoeda(subtotal) << "\n";
    if (descontoAplicado)
        cout << "Desconto (" << numeroParaTexto(taxaDesconto) << "%): -"
             << formatarMoeda(subtotal - getTotal()) << "\n";
    else
        cout << "Desconto de " << numeroParaTexto(taxaDesconto) << "% disponivel (ainda nao aplicado)\n";
    cout << "Total: " << formatarMoeda(getTotal()) << "\n";
    registrar("Carrinho exibido");
}

string CarrinhoPremium::getTipo() const {
    return "Premium";
}

// Leitura de dados do teclado (retornam false se a entrada acabar)

string aparar(const string& texto) {
    size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == string::npos)
        return "";
    size_t fim = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fim - inicio + 1);
}

bool lerTexto(const string& mensagem, string& texto) {
    cout << mensagem;
    while (getline(cin, texto)) {
        texto = aparar(texto);
        if (!texto.empty())
            return true;
        cout << "Campo obrigatorio. " << mensagem;
    }
    return false;
}

bool lerInteiro(const string& mensagem, int minimo, int maximo, int& valor) {
    string linha;
    cout << mensagem;
    while (getline(cin, linha)) {
        istringstream entrada(linha);
        char sobra;
        if (entrada >> valor && !(entrada >> sobra) && valor >= minimo && valor <= maximo)
            return true;
        cout << "Valor invalido. Digite um numero de " << minimo << " a " << maximo << ": ";
    }
    return false;
}

bool lerDecimal(const string& mensagem, double minimo, double maximo, double& valor) {
    string linha;
    cout << mensagem;
    while (getline(cin, linha)) {
        // aceita virgula ou ponto como separador decimal
        for (size_t i = 0; i < linha.size(); i++) {
            if (linha[i] == ',')
                linha[i] = '.';
        }
        istringstream entrada(linha);
        char sobra;
        if (entrada >> valor && !(entrada >> sobra) && valor >= minimo && valor <= maximo)
            return true;
        cout << "Valor invalido. Digite um valor de " << formatarDecimal(minimo) << " a "
             << formatarDecimal(maximo) << ": ";
    }
    return false;
}

// Funcoes do menu

Carrinho* buscarCarrinho(const vector<Carrinho*>& carrinhos, const string& codigo) {
    for (size_t i = 0; i < carrinhos.size(); i++) {
        if (mesmoTexto(carrinhos[i]->getCodigo(), codigo))
            return carrinhos[i];
    }
    return NULL;
}

void listarCarrinhos(const vector<Carrinho*>& carrinhos) {
    if (carrinhos.empty()) {
        cout << "Nenhum carrinho cadastrado.\n";
        return;
    }

    cout << "\n" << left << setw(10) << "Codigo" << setw(10) << "Tipo" << setw(20) << "Cliente"
         << right << setw(6) << "Itens" << setw(16) << "Total" << "\n";
    for (size_t i = 0; i < carrinhos.size(); i++) {
        Carrinho* c = carrinhos[i];
        cout << left << setw(10) << c->getCodigo() << setw(10) << c->getTipo() << setw(20) << c->getCliente()
             << right << setw(6) << c->getQuantidadeItens() << setw(16) << formatarMoeda(c->getTotal()) << "\n";
    }
}

Carrinho* selecionarCarrinho(const vector<Carrinho*>& carrinhos) {
    if (carrinhos.empty()) {
        cout << "Nenhum carrinho cadastrado. Cadastre um carrinho primeiro (opcao 1).\n";
        return NULL;
    }

    listarCarrinhos(carrinhos);
    string codigo;
    if (!lerTexto("Codigo do carrinho: ", codigo))
        return NULL;

    Carrinho* carrinho = buscarCarrinho(carrinhos, codigo);
    if (carrinho == NULL)
        cout << "Carrinho " << codigo << " nao encontrado.\n";
    return carrinho;
}

void cadastrarCarrinho(vector<Carrinho*>& carrinhos) {
    int tipo = 0;
    string codigo;
    string cliente;

    if (!lerInteiro("Tipo do carrinho (1 - Comum, 2 - Premium): ", 1, 2, tipo))
        return;
    if (!lerTexto("Codigo do carrinho: ", codigo))
        return;
    if (buscarCarrinho(carrinhos, codigo) != NULL) {
        cout << "Ja existe um carrinho com o codigo " << codigo << ".\n";
        return;
    }
    if (!lerTexto("Nome do cliente: ", cliente))
        return;

    if (tipo == 1) {
        int limite = 0;
        if (!lerInteiro("Limite de itens: ", 1, 1000, limite))
            return;
        carrinhos.push_back(new CarrinhoComum(codigo, cliente, limite));
    } else {
        double taxa = 0.0;
        if (!lerDecimal("Taxa de desconto (%): ", 0.01, 100.0, taxa))
            return;
        carrinhos.push_back(new CarrinhoPremium(codigo, cliente, taxa));
    }
    cout << "Carrinho " << codigo << " cadastrado com sucesso.\n";
}

void adicionarProduto(const vector<Carrinho*>& carrinhos) {
    IOperacoesCarrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho == NULL)
        return;

    string nome;
    double preco = 0.0;
    int qtd = 0;
    if (!lerTexto("Nome do produto: ", nome))
        return;
    if (!lerDecimal("Preco unitario (R$): ", 0.01, 1000000.0, preco))
        return;
    if (!lerInteiro("Quantidade: ", 1, 1000, qtd))
        return;

    if (carrinho->adicionarItem(nome, preco, qtd))
        cout << "Produto adicionado.\n";
    else
        cout << "Nao foi possivel adicionar o produto.\n";
}

void removerProduto(const vector<Carrinho*>& carrinhos) {
    IOperacoesCarrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho == NULL)
        return;

    string nome;
    if (!lerTexto("Nome do produto a remover: ", nome))
        return;

    if (carrinho->removerItem(nome))
        cout << "Produto removido.\n";
    else
        cout << "Produto nao encontrado neste carrinho.\n";
}

void mostrarTotal(const vector<Carrinho*>& carrinhos) {
    IOperacoesCarrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho != NULL)
        cout << "Total do carrinho: " << formatarMoeda(carrinho->consultarTotal()) << "\n";
}

void mostrarCarrinho(const vector<Carrinho*>& carrinhos) {
    IOperacoesCarrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho != NULL)
        carrinho->exibirCarrinho();
}

void aplicarDescontoPremium(const vector<Carrinho*>& carrinhos) {
    Carrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho == NULL)
        return;

    // so o carrinho que realiza a interface IDesconto pode receber desconto
    IDesconto* desconto = dynamic_cast<IDesconto*>(carrinho);
    if (desconto == NULL) {
        cout << "Desconto disponivel apenas para carrinho premium.\n";
        carrinho->registrar("Tentativa de aplicar desconto: carrinho comum nao tem desconto");
    } else {
        desconto->aplicarDesconto();
    }
}

void verHistorico(const vector<Carrinho*>& carrinhos) {
    Carrinho* carrinho = selecionarCarrinho(carrinhos);
    if (carrinho != NULL)
        carrinho->exibirHistorico();
}

void mostrarMenu() {
    cout << "\n========== LOJA VIRTUAL ==========\n"
         << "1 - Cadastrar carrinho\n"
         << "2 - Adicionar produto\n"
         << "3 - Remover produto\n"
         << "4 - Consultar total\n"
         << "5 - Exibir carrinho\n"
         << "6 - Aplicar desconto (premium)\n"
         << "7 - Ver historico do carrinho\n"
         << "8 - Listar carrinhos\n"
         << "0 - Sair\n";
}

int main() {
    vector<Carrinho*> carrinhos;
    int opcao = -1;

    while (opcao != 0) {
        mostrarMenu();
        if (!lerInteiro("Opcao: ", 0, 8, opcao))
            break;

        switch (opcao) {
        case 1:
            cadastrarCarrinho(carrinhos);
            break;
        case 2:
            adicionarProduto(carrinhos);
            break;
        case 3:
            removerProduto(carrinhos);
            break;
        case 4:
            mostrarTotal(carrinhos);
            break;
        case 5:
            mostrarCarrinho(carrinhos);
            break;
        case 6:
            aplicarDescontoPremium(carrinhos);
            break;
        case 7:
            verHistorico(carrinhos);
            break;
        case 8:
            listarCarrinhos(carrinhos);
            break;
        case 0:
            cout << "Encerrando o sistema.\n";
            break;
        default:
            cout << "Opcao invalida.\n";
            break;
        }
    }

    for (size_t i = 0; i < carrinhos.size(); i++)
        delete carrinhos[i];
    carrinhos.clear();

    return 0;
}
