#include <iostream>
#include <cstring>
#include <crypt.h>

// inspiratie:
// proiectul rezolva problemele legate cu menajarea fisierelor dintr-un calculator 
// cand mai multe persoane le vor modifica
// https://www.youtube.com/watch?v=dQw4w9WgXcQ

class Calculator
{
	class ID_manager
	{
		bool taken_ids[1<<16];
	public:
		int get_valid_id()
		{
			int i;
			for (i = 0; i < (1<<16) && !taken_ids[i]; i++);
			return i;
		}
		void take_id(const int i) { taken_ids[i] = 1; }
	}grup_id, user_id;
	class Grup;
	class Utilizator
	{
		static constexpr const char salt[50] = "$5$bpKU3bUSQLwX87z/$\0";
		char* password;
		int id;
		char* nume;
		struct nod
		{
			Grup *grup;
			nod* next;
			nod(Grup *g) : grup(g), next(NULL) {}
		};
		nod* Lista = NULL, *tail = NULL;
	public:
		Utilizator(const char* nume, const char* parola, const int id) : id(id)
		{
			this->nume = new char[1+strlen(nume)];
			strcpy(this->nume, nume);
			char* buff = crypt(password, salt);
			password = new char[1 + strlen(buff)];
			strcpy(password, buff);
		}
		int get_id() const { return id; }
		char* get_nume() const
		{
			char* ret = new char[1+strlen(nume)];
			strcpy(ret, nume);
			return ret;
		}
		Utilizator& change_nume(const char* nume)
		{
			delete[] this->nume;
			this->nume = new char[1+strlen(nume)];
			strcpy(this->nume, nume);
			return *this;
		}
		void add_grup(Grup *g)
		{
			if (Lista == NULL)
			{
				Lista = new nod(g);
				tail = Lista;
				return;
			}
			tail->next = new nod(g);
			tail = tail->next;
		}
		void remove_grup(Grup *g)
		{
			if (Lista == NULL) return;
			if (*Lista->grup == *g)
			{
				nod* p = Lista->next;
				if (tail == Lista) tail = NULL;
				delete Lista;
				Lista = p;
			}
			for (nod* it = Lista; it != NULL; it = it->next)
				if (it->next->grup == g)
				{
					nod* p = it->next;
					it->next = p->next;
					if (tail == p) tail = it;
					delete p;
					return;
				}
		}
		bool operator==(const Utilizator& u)
		{
			return id == u.id;
		}
		bool operator!=(const Utilizator& u)
		{
			return id != u.id;
		}
		~Utilizator()
		{
			delete[] password;
			delete[] nume;
			nod* p = Lista, *q;
			while (p)
			{
				q = p->next;
				delete p;
				p = q;
			}
		}
	};
	class Grup
	{
		int id;
		char* nume;
		struct nod
		{
			Utilizator* user;
			nod* next;
			nod(Utilizator* u) : user(u), next(NULL) {}
		};
		nod* Lista = NULL, *tail = NULL;
	public:
		Grup(const char* nume, const int id)
		{
			this->nume = new char[1+strlen(nume)];
			strcpy(this->nume, nume);
			this->id = id;
		}
		int get_id() const { return id; }
		char* get_nume() const
		{
			char* ret = new char[1+strlen(nume)];
			strcpy(ret, nume);
			return ret;
		}
		Grup& change_nume(const char* nume)
		{
			delete[] this->nume;
			this->nume = new char[1+strlen(nume)];
			strcpy(this->nume, nume);
			return *this;
		}
		bool operator==(const Grup& g)
		{
			return id == g.id;
		}
		bool operator!=(const Grup& g)
		{
			return id != g.id;
		}
		void add_user(Utilizator* u)
		{
			if (Lista == NULL)
			{
				Lista = new nod(u);
				tail = Lista;
				return;
			}
			tail->next = new nod(u);
			tail = tail->next;
		}
		void remove_user(Utilizator* u)
		{
			if (Lista == NULL) return;
			if (Lista->user == u)
			{
				nod* p = Lista->next;
				if (tail == Lista) tail = NULL;
				delete Lista;
				Lista = p;
			}
			for (nod* it = Lista; it != NULL; it = it->next)
				if (it->next->user == u)
				{
					nod* p = it->next;
					it->next = p->next;
					if (tail == p) tail = it;
					delete p;
					return;
				}
		}
		~Grup()
		{
			delete[] nume;
			nod* p = Lista, *q;
			while (p)
			{
				q = p->next;
				delete p;
				p = q;
			}
		}
	};
	Grup grupuri[1<<16];
	Utilizator utilizatori[1<<16];
	class Fisier
	{
		struct nod_grup
		{
			Grup *grup;
			nod_grup* next;
			char permisiuni;
			nod_grup(Grup *g, char perm) : grup(g), next(NULL), permisiuni(perm) {}
		};
		nod_grup* Lista_g = NULL, *tail_g = NULL;

		struct nod_u
		{
			Utilizator* user;
			nod_u* next;
			char permisiuni;
			nod_u(Utilizator* u, char perm) : user(u), next(NULL), permisiuni(perm) {}
		};
		nod_u* Lista_u = NULL, *tail_u = NULL;
	public:
		
	};
public:	
};

int main()
{
	return 0;
}
